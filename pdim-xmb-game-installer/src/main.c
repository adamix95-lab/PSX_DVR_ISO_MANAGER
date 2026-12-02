/* PDIM 1.2 HDD installer for Sony PSX DESR-7000 / PP.DVRISO.
 * NO writes at startup. Every disk write requires TWO confirmations.
 * Do not format or delete an existing partition; preserve ART and CNF.
 */
#include "sg_installer.h"
#include "sg_metadata.h"
#include "sg_policy.h"
#include "sg_usb_assets.h"
#include "sg_exec_probe.h"
#include "sg_kelf_payload.h"
#include <libcdvd.h>
#include <debug.h>
#include <libpad.h>
#include <elf-loader.h>
#include <loadfile.h>
#include <sbv_patches.h>
#include <sifrpc.h>
#include <iopcontrol.h>
#include <delaythread.h>
#include <kernel.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define NEWLIB_PORT_AWARE
#include <fileXio_rpc.h>
#include <io_common.h>

#define MODULE(name) \
 extern unsigned char name##_irx[] __attribute__((aligned(16))); \
 extern unsigned int size_##name##_irx
MODULE(iomanX);
MODULE(fileXio);
MODULE(dev9_ns);
MODULE(ps2atad);
MODULE(ps2hdd_psx1);
MODULE(ps2fs);
MODULE(bdm);
MODULE(bdmfs_fatfs);
MODULE(usbd);
MODULE(usbmass_bd);
MODULE(sio2man);
MODULE(padman);
MODULE(dvrdrv);
MODULE(dvrfile);
/* Global read-only timing diagnostics: compressed .rodata before drivers,
 * verified decoded .bss after driver/PAD initialization. */
uint32_t sg_kelf_crc_entry;
uint32_t sg_kelf_crc_postinit;
unsigned int sg_kelf_len_entry;
unsigned int sg_kelf_len_postinit;

static unsigned char pad_buffer[256] __attribute__((aligned(64)));
static unsigned char pad_init_stack[16384] __attribute__((aligned(64)));
static volatile int pad_init_done;
static volatile int pad_init_stage;
static volatile int pad_init_rc;
extern void *_gp;
static const char hdd_args[]="-o\0" "4\0" "-n\0" "20";
static const char pfs_args[]="-m\0" "4\0" "-o\0" "10\0" "-n\0" "40";
typedef char hdd_args_size[(sizeof(hdd_args)==11)?1:-1];
typedef char pfs_args_size[(sizeof(pfs_args)==17)?1:-1];

/* HDD 1.0 NETFIX's proven strategy: reset IOP before installing our
 * driver set. Reusing the launcher's IO/File_Manager module by name can
 * misidentify the stock IOMAN as the newer iomanX export library.
 * fileXio then fails with IOP dependency error -200. Never allow any
 * disk write unless this initialization completes successfully.
 */
static int reset_iop_bounded(void) {
    int started=0,synced=0;
    scr_printf("STAGE IOP RESET: CLEAN MODULE SET - NO HDD WRITE\n");
    for(int i=0;i<200;i++) {
        if(SifIopReset("",0)) {started=1;break;}
        DelayThread(50000);
    }
    if(!started) {
        scr_printf("IOP RESET REQUEST TIMEOUT\n");
        return -101;
    }
    for(int i=0;i<400;i++) {
        if(SifIopSync()) {synced=1;break;}
        DelayThread(50000);
    }
    if(!synced) {
        scr_printf("IOP SYNC TIMEOUT\n");
        return -102;
    }
    sceSifInitRpc(0);
    sbv_patch_enable_lmb();
    sbv_patch_disable_prefix_check();
    sbv_patch_fileio();
    return 0;
}
static int load(const char *name,void *data,
                unsigned int size,const char *args,unsigned args_size) {
    int rv=0;
    int id=SifExecModuleBuffer(data,size,args_size,(void*)args,&rv);
    scr_printf("LOAD %-12s id=%d rv=%d\n",name,id,rv);
    /* Pass the real IOP error (e.g. dependency -200), no generic -100. */
    return id<0?id:(rv<0?rv:0);
}
#define LOAD(n) do { \
  int rc_load=load(#n,n##_irx,size_##n##_irx,NULL,0); \
  if(rc_load<0) return rc_load; \
} while(0)
static int setup_modules(void) {
    int rc=reset_iop_bounded();
    if(rc<0)return rc;
    /* Exactly like the working PDIM HDD 1.0 startup: install iomanX
     * exports before fileXio, then a single proven DEV9 provider. */
    LOAD(iomanX);
    LOAD(fileXio);
    LOAD(dev9_ns);
    LOAD(ps2atad);
    rc=load("ps2hdd",ps2hdd_psx1_irx,
            size_ps2hdd_psx1_irx,hdd_args,sizeof(hdd_args));
    if(rc<0)return rc;
    rc=load("ps2fs",ps2fs_irx,size_ps2fs_irx,
            pfs_args,sizeof(pfs_args));
    if(rc<0)return rc;
    rc=fileXioInit();
    scr_printf("fileXioInit=%d\n",rc);
    if(rc<0)return rc;
    /* Mirror proven HDD Manager: CD/DVD notice BEFORE DVR modules,
       and before loading the USB and PAD drivers. */
    if(sceCdInit(SCECdINoD)<=0)return -201;
    u32 notice=0;
    if(sceCdNoticeGameStart(0,&notice)<0)return -202;
    DelayThread(500000);
    LOAD(dvrdrv);
    LOAD(dvrfile);
    LOAD(bdm);
    LOAD(bdmfs_fatfs);
    LOAD(usbd);
    LOAD(usbmass_bd);
    LOAD(sio2man);
    LOAD(padman);
    return 0;
}
#undef LOAD
/* On the DESR, PADMAN RPC can hang during startup from wLE-R3Z.
 * Keep it in a bounded EE worker. On timeout, NEVER enable HDD writes.
 */
static void pad_init_thread(void *unused) {
    (void)unused;
    pad_init_stage=1;
    int rc=padInit(0);
    pad_init_stage=2;
    if(rc>=0)rc=padPortOpen(0,0,pad_buffer)>0?0:-EIO;
    pad_init_rc=rc;
    pad_init_done=1;
    ExitDeleteThread();
}
static int pad_initialize_bounded(void) {
    ee_thread_t t;
    ee_thread_status_t parent;
    memset(&t,0,sizeof(t));
    pad_init_done=0;
    pad_init_stage=0;
    pad_init_rc=-EIO;
    if(ReferThreadStatus(GetThreadId(),&parent)<0 || parent.current_priority>=127)
        return -EIO;
    t.func=pad_init_thread;
    t.stack=pad_init_stack;
    t.stack_size=sizeof(pad_init_stack);
    t.gp_reg=&_gp;
    t.initial_priority=parent.current_priority+1;
    int id=CreateThread(&t);
    if(id<0)return id;
    if(StartThread(id,NULL)<0){DeleteThread(id);return -EIO;}
    for(int i=0;i<1000;i++){
        if(pad_init_done)return pad_init_rc;
        DelayThread(10000);
    }
    /* Do not terminate a thread which may own an active IOP RPC buffer. */
    return -ETIMEDOUT;
}
/* After our IOP reset, the USB mass-storage block device may need a
 * few moments to enumerate. Bound the poll: never hang or write APA. */
static int usb_wait_ready(void) {
    for(int attempt=0;attempt<60;attempt++) {
        int fd=fileXioDopen("mass0:/");
        if(fd>=0) {
            fileXioDclose(fd);
            return 1;
        }
        DelayThread(100000);
    }
    return 0;
}
/* Fixed console coordinates avoid cumulative indents and line wraps. */

static int selected=0;
static int lang_en=0;
static void display(void) {
  scr_setbgcolor(0x000000);
  scr_setfontcolor(0xffffff);
  scr_clear();
  scr_setXY(2,2);
  scr_printf("PDIM XMB GAME INSTALLER 0.5B USB HTTPS\n");
  scr_setXY(2,4);
  scr_printf("Games: %d   Page %d/%d  Lang: %s\n",
    sg_count,sg_count?selected/12+1:0,sg_count?(sg_count+11)/12:0,
    lang_en?"ENGLISH":"SYSTEM");
  if(sg_count>0) {
    const sg_game *g=&sg_games[selected];
    scr_setXY(2,7);
    scr_printf("ISO: %.64s\n",g->filename);
    scr_setXY(2,9);
    scr_printf("GAME ID: %s\n",g->game_id[0]?g->game_id:"NOT IN INDEX");
    scr_setXY(2,12);
    const char *source=g->id_source==SG_ID_SOURCE_INDEX?"COVERS.IDX":
       g->id_source==SG_ID_SOURCE_BACKUP?"COVERS.BAK":
       g->id_source==SG_ID_SOURCE_SCAN_LOG?"COVER_SCAN.LOG":
       g->id_source==SG_ID_SOURCE_ISO?"ISO PROBE":"UNKNOWN";
    scr_printf("ID SOURCE: %s\n",source);
    scr_setXY(2,10);
    scr_printf("TARGET: %s\n",g->partition[0]?g->partition:"NOT AVAILABLE");
    scr_setXY(2,11);
    scr_printf("COVER: %s\n",g->cover_available?"ART FOUND (USB/HDD)":"NO ART - ADD 140x200 PNG ON USB");
  } else {
    scr_setXY(2,7);
    scr_printf("NO DVR ISO GAMES FOUND. CHECK DVR STORAGE.\n");
  }
  scr_setXY(2,14);
  scr_printf("UP / DOWN : SELECT GAME     LEFT / RIGHT : PAGE\n");
  scr_setXY(2,16);
  scr_printf("SELECT    : SYSTEM / ENGLISH\n");
  scr_setXY(2,18);
  scr_printf("SQUARE    : INSPECT TARGET (READ ONLY)\n");
  scr_setXY(2,19);
#if SG_SAFE_RO_BUILD
  scr_printf("X         : DISABLED (READ-ONLY HARDWARE TEST)\n");
  scr_setXY(2,20);
  scr_printf("TRIANGLE  : DISABLED (NO APA WRITES)\n");
#else
  scr_printf("X         : CREATE PARTITION + COPY FILES\n");
  scr_setXY(2,20);
  scr_printf("TRIANGLE  : REGISTER XMB (AFTER CORE PASS)\n");
#endif
  scr_setXY(2,21);
  scr_printf("R1        : GAME INFO FROM USB (READ ONLY)\n");
  scr_setXY(2,22);
  scr_printf("R2        : DOWNLOAD SELECTED COVER HTTPS -> USB\n");
  scr_setXY(2,23);
  scr_printf("CIRCLE    : EXIT\n");
  scr_setXY(2,25);
  scr_printf("WARNING: APA WRITES. VERIFY FULL SECTOR BACKUP.");
}
static unsigned buttons_prev=0xffff;
static unsigned poll_keys(void) {
  struct padButtonStatus pad;
  unsigned pressed=0;
  if(padRead(0,0,&pad)>0) {
    unsigned held=0xffffu ^ pad.btns;
    pressed=held & ~buttons_prev;
    buttons_prev=held;
    return pressed | (held<<16);
  }
  DelayThread(10000);
  return 0;
}
static void clear_keys(void) {
  unsigned held=0xffffu;
  for(int i=0;i<250;i++) {
    struct padButtonStatus p;
    if(padRead(0,0,&p)>0) {
      held=0xffffu ^ p.btns;
      buttons_prev=held;
      if(!held) return;
    }
    DelayThread(20000);
  }
}
static void pause_result(int rc) {
  scr_printf("\nSTATUS: %s (%d)\n",rc>=0?"PASS":"FAIL",rc);
  if(rc<0) scr_printf("REASON: %s\n",sg_error(rc));
  if(rc==-61) scr_printf("STRICT FILE CHECK, NOT XMB BOOT STATUS\n");
  if(rc==2) scr_printf("ID: COVERS.IDX FALLBACK; INSTALLED FILES VERIFIED\n");
  if(rc==3) scr_printf("ID: PDIM INDEX / SCAN LOG; TARGET UNUSED\n");
  if(rc==4) scr_printf("ID: PDIM INDEX; DVR RANDOM-READ UNSUPPORTED\n");
  if(rc==5) scr_printf("ID: PDIM INDEX; NEW TARGET; READ UNSUPPORTED\n");
  if(rc==6) scr_printf("INSTALLED MODE: SYSTEM. SELECT SYSTEM.\n");
  if(rc==7) scr_printf("INSTALLED MODE: ENGLISH. SELECT ENGLISH.\n");
  scr_printf("X / O: RETURN TO GAME LIST\n");
  clear_keys();
  for(;;) if(poll_keys()&(PAD_CROSS|PAD_CIRCLE)) break;
}
/* 0.5A USB-first: PC helper writes to USB:/PDIM_XMB/GAME_DATA.
 * On the PSX R1 only inspects a validated FAT32 USB cache.
 * Never modifies XMB, CNF, GAME_DATA, ISO, APA or installed shortcuts. */
static void show_metadata(const sg_game *g) {
  sg_game_metadata m;
  int rc=sg_meta_read_game(g,&m);
  scr_setbgcolor(0x000000);
  scr_setfontcolor(0xffffff);
  scr_clear();
  scr_setXY(2,2);
  scr_printf("PDIM XMB GAME INSTALLER 0.5A - GAME INFO\n");
  scr_setXY(2,4);
  scr_printf("ISO: %.62s\n",g->filename);
  scr_setXY(2,5);
  scr_printf("GAME ID: %s\n",g->game_id[0]?g->game_id:"UNKNOWN");
  scr_setXY(2,7);
  if(rc==1) {
    scr_printf("METADATA: VALID / SOURCE: PSXDatacenter\n");
    scr_setXY(2,9);scr_printf("TITLE: %.64s\n",m.title);
    scr_setXY(2,11);scr_printf("PUBLISHER: %.48s\n",m.publisher);
    scr_setXY(2,12);scr_printf("DEVELOPER: %.48s\n",m.developer);
    scr_setXY(2,13);scr_printf("GENRE: %.60s\n",m.genre);
    scr_setXY(2,14);scr_printf("RELEASE: %.10s  REGION: %.15s\n",
                             m.date,m.region);
  } else if(rc==0) {
    scr_printf("NO CACHED DATA FOR THIS GAME ID\n");
    scr_setXY(2,10);scr_printf("PUT TXT ON mass0:/PDIM_XMB/GAME_DATA\n");
  } else if(rc==-2) {
    scr_printf("CACHE INVALID OR WRONG GAME ID - IGNORED\n");
  } else {
    scr_printf("USB GAME DATA READ ERROR - NO WRITES\n");
  }
  scr_setXY(2,18);
  scr_printf("INFO ONLY - NO APA, PFS OR XMB WRITES\n");
  scr_setXY(2,20);
  scr_printf("X / O: RETURN TO GAME LIST\n");
  clear_keys();
  for(;;)if(poll_keys()&(PAD_CROSS|PAD_CIRCLE))break;
}

/* 0.5B worker is a separate ELF with its OWN isolated IOP reset, NETFIX
 * PS2SDK, pinned wolfSSL/Roughtime/CA and FAT .PART readback+rename.
 * Only validates and writes a *new* cover on USB, never APA/PFS.
 * The standalone XMB installer still owns every explicit APA operation.
 */
#define SG_COVER_HTTPS_WORKER "mass0:/PDIM_XMB/COVER_HTTPS_V05.ELF"
static void download_selected_cover(sg_game *g) {
  char ticks_arg[9],path[96],probe[96];
  char *args[3]={"0",ticks_arg,NULL};
  unsigned int ticks;
  int fd,rc;
  if(!g) return;
  if(!g->game_id[0]) {
    /* Only the selected ISO is scanned; a found ID is not guessed from
     * an arbitrary filename or URL. No ART prerequisite for downloads. */
    char found[SG_ID]={0};
    rc=sg_probe_iso_id(g->filename,found);
    if(rc!=1) {
      scr_clear();
      scr_printf("NO VERIFIED GAME ID. USE PDIM COVERS.IDX ON USB.\n");
      pause_result(-67);
      return;
    }
    memcpy(g->game_id,found,SG_ID);
    g->id_source=SG_ID_SOURCE_ISO;
    if(!sg_target_partition(g->filename,g->game_id,
                            g->partition,sizeof(g->partition))) {
      pause_result(-65);
      return;
    }
  }
  /* Cached COVERS.IDX can be stale if a user replaced an ISO under the
   * same filename. A positively different LIVE boot ID blocks download;
   * unsupported DVR sector seeks still allow the verified cache fallback. */
  rc=sg_check_iso_id(g);
  if(rc<0) {
    pause_result(rc==SG_ISO_ID_MISMATCH?-63:-62);
    return;
  }
  if(!sg_usb_asset_path(0,SG_USB_COVER,g->game_id,path,sizeof(path)) ||
     !sg_usb_asset_path(1,SG_USB_COVER,g->game_id,probe,sizeof(probe))) {
    pause_result(-65);
    return;
  }
  fd=fileXioOpen(path,FIO_O_RDONLY,0);
  if(fd<0)fd=fileXioOpen(probe,FIO_O_RDONLY,0);
  if(fd>=0) {
    fileXioClose(fd);
    scr_clear();
    scr_printf("USB COVER ALREADY PRESENT FOR %s\n",g->game_id);
    scr_printf("NO NETWORK OR FILE WRITE NEEDED\n");
    pause_result(0);
    return;
  }
  scr_setbgcolor(0x000000);scr_setfontcolor(0xffffff);scr_clear();
  scr_printf("HTTPS DOWNLOAD - ONE COVER ONLY\n");
  scr_printf("ID: %s\n",g->game_id);
  scr_printf("TO: mass0:/PDIM_XMB/ART/%s_COV.png\n",g->game_id);
  scr_printf("HTTPS worker: pinned CA, signed UTC, PNG CRC\n");
  scr_printf("ONLY NEW USB ART .PART FILES; NO APA/PFS WRITE\n");
  scr_printf("X: CONNECT AND DOWNLOAD    O: CANCEL\n");
  clear_keys();
  for(;;) {
    unsigned k=poll_keys()&0xffffu;
    if(k&PAD_CIRCLE)return;
    if(k&PAD_CROSS)break;
  }
  /* COP0 Count is an input to the already hardware-tested CPU-entropy
   * expansion in the worker; no weak test fallback or reused seed file. */
  __asm__ volatile ("mfc0 %0, $9" : "=r" (ticks));
  snprintf(ticks_arg,sizeof(ticks_arg),"%08x",ticks);
  args[2]=g->game_id;
  rc=LoadELFFromFile(SG_COVER_HTTPS_WORKER,3,args);
  /* Successful LoadELFFromFile transfers execution, never returns here.
   * If ELF is absent, show the error without touching the HDD. */
  scr_clear();
  scr_printf("HTTPS WORKER LOAD FAILED: %d\n",rc);
  scr_printf("CHECK USB:/PDIM_XMB/COVER_HTTPS_V05.ELF\n");
  pause_result(rc<0?rc:-744);
}

#if !SG_SAFE_RO_BUILD
static int confirm_apa(const sg_game *g,int is_xmb) {
  /* Reject an invalid source BEFORE warning, and recheck after explicit
   * confirmation. The write functions perform their own final gates. */
  if(sg_kelf_check()<0)return 0;
  scr_setbgcolor(0x000000);
  scr_setfontcolor(0xff4444);
  scr_clear();
  scr_setXY(2,3);
  scr_printf("WARNING: APA DISK WRITE! FULL SECTOR BACKUP FIRST\n");
  scr_setXY(2,6);
  scr_printf("Selected ISO: %.60s\n",g->filename);
  scr_setXY(2,8);
  scr_printf("Target partition: %s\n",g->partition);
  scr_setXY(2,10);
  scr_printf(is_xmb?"ACTION: WRITE XMB HEADER (TARGET ONLY)\n":
                     "ACTION: CREATE NEW 128 MiB PARTITION + PFS FILES\n");
  int id_check=sg_check_iso_id(g);
  scr_setXY(2,12);
  if(id_check==SG_ISO_ID_MATCH)
    scr_printf("GAME ID: ISO / COVERS.IDX MATCH\n");
  else if(id_check==SG_ISO_ID_INDEX_ONLY)
    scr_printf("GAME ID: PDIM INDEX (ISO ID UNKNOWN)\n");
  else if(id_check==SG_ISO_ID_INDEX_READER)
    scr_printf("GAME ID: PDIM INDEX (DVR READ LIMIT)\n");
  else {
    scr_printf("GAME ID ERROR (%d). WRITE CANCELLED.\n",id_check);
    return 0;
  }
  scr_setXY(2,13);
  scr_printf("MODIFYING APA MAY DAMAGE SONY DVR HDD STRUCTURE.\n");
  scr_setXY(2,15);
  scr_printf("X: CONTINUE     O: CANCEL\n");
  clear_keys();
  for(;;) {
    unsigned keys=poll_keys()&0xffffu;
    if(keys&PAD_CIRCLE) return 0;
    if(keys&PAD_CROSS) break;
  }
  scr_setXY(2,19);
  scr_printf("FINAL CONFIRM: HOLD L1 + R1 AND PRESS X\n");
  scr_setXY(2,21);
  scr_printf("O: ABORT WITHOUT ANY NEW WRITE\n");
  clear_keys();
  for(;;) {
    unsigned keys=poll_keys();
    if((keys&0xffffu)&PAD_CIRCLE) return 0;
    if(((keys&0xffffu)&PAD_CROSS) &&
       ((keys>>16)&(PAD_L1|PAD_R1))==(PAD_L1|PAD_R1))
      return sg_kelf_check()==0;
  }
}
#endif /* !SG_SAFE_RO_BUILD */
int main(void) {
  /* FIRST application operation: before scr_init, IOP reset, and modules.
   * Snapshot the pinned blob while it is still the freshly loaded ELF.
   * No PFS/APA reads or writes are involved here. */
  sg_kelf_len_entry=sg_kelf_compressed_size();
  sg_kelf_crc_entry=sg_kelf_compressed_crc();
  init_scr();
  scr_setCursor(0);
  scr_printf("PDIM XMB GAME INSTALLER 0.5B USB HTTPS\n");
  scr_printf("Initializing PSX HDD, USB, DVR modules (NO WRITES)...\n");
  int rc=setup_modules();
  if(rc<0) {
    scr_printf("MODULE FAILURE %d. NO DISK WRITE. REBOOT.\n",rc);
    for(;;) DelayThread(1000000);
  }
  rc=pad_initialize_bounded();
  if(rc<0) {
    scr_printf("PAD ERROR %d. NO DISK WRITE. REBOOT.\n",rc);
    for(;;) DelayThread(1000000);
  }
  if(usb_wait_ready())
    scr_printf("USB FAT32 READY (mass0)\n");
  else
    scr_printf("WARN: mass0 NOT READY - USB DATA NOT AVAILABLE\n");
  /* Decode only after both IOP/PAD init have completed. Bad source means
   * read-only menu remains available but X/TRIANGLE are fail-closed. */
  int kelf_rc=sg_kelf_prepare();
  sg_kelf_len_postinit=size_execute_kelf;
  sg_kelf_crc_postinit=kelf_rc==0?
        sg_crc_bytes(execute_kelf,(int)sg_kelf_len_postinit):0;
  if(kelf_rc!=0)
    scr_printf("KELF SOURCE ERROR %d - APA WRITES DISABLED\n",kelf_rc);
  buttons_prev=0xffff;
  rc=sg_scan();
  if(rc<0) {
    scr_printf("DVR / ART SCAN FAILED: %d (%s)\n",rc,sg_error(rc));
    scr_printf("No writes performed. Reboot or exit with O.\n");
    clear_keys();
    for(;;) if(poll_keys()&PAD_CIRCLE) break;
    padPortClose(0,0);
    padEnd();
    return 2;
  }
  for(;;) {
    display();
    clear_keys();
    unsigned keys=0;
    do {keys=poll_keys()&0xffffu;} while(!keys);
    if(keys&PAD_CIRCLE) break;
    if(keys&PAD_SELECT){lang_en=!lang_en;continue;}
    if(keys&PAD_UP){if(sg_count)selected=(selected+sg_count-1)%sg_count;continue;}
    if(keys&PAD_DOWN){if(sg_count)selected=(selected+1)%sg_count;continue;}
    if(keys&PAD_LEFT){if(sg_count)selected=selected>=12?selected-12:0;continue;}
    if(keys&PAD_RIGHT){if(sg_count)selected=(selected+12)<sg_count?selected+12:sg_count-1;continue;}
    if(!sg_count)continue;
    const sg_game *g=&sg_games[selected];
    if(keys&PAD_R1){show_metadata(g);continue;}
    if(keys&PAD_R2){download_selected_cover(&sg_games[selected]);continue;}
    if(keys&PAD_SQUARE){
      scr_clear();
      scr_printf("READ-ONLY PREFLIGHT: %s\n",g->partition);
      /* Show RAM-reference CRC even on PASS. A prior PASS (2) may have
       * compared two buffers mutated in the same way. All operations are
       * read-only; the constant below is pinned to official release 1.2. */
      unsigned int length=size_execute_kelf;
      uint32_t current=length==SG_KELF_PINNED_SIZE?
          sg_crc_bytes(execute_kelf,(int)length):0;
      scr_printf("KELF PINNED: CRC=%08lX SIZE=%lu\n",
          (unsigned long)SG_KELF_PINNED_CRC,
          (unsigned long)SG_KELF_PINNED_SIZE);
      scr_printf("KELF ZSOURCE: SIZE=%lu CRC=%08lX\n",
          (unsigned long)sg_kelf_len_entry,
          (unsigned long)sg_kelf_crc_entry);
      scr_printf("KELF ZCHECK: %s EXPECT=%08lX\n",
          sg_kelf_compressed_crc()==sg_kelf_compressed_expected_crc()?
            "PASS":"FAIL",
          (unsigned long)sg_kelf_compressed_expected_crc());
      scr_printf("KELF DECODE: INIT=%08lX NOW=%08lX %s\n",
          (unsigned long)sg_kelf_crc_postinit,
          (unsigned long)current,
          sg_kelf_check()==0?"PASS":"FAIL");
      if(sg_kelf_check()!=0)
        scr_printf("WARN: KELF SOURCE/RAM NOT VERIFIED; WRITES BLOCKED\n");
      int id_rc=sg_resolve_selected((sg_game *)g);
      int check=id_rc<0?id_rc:sg_preflight(g,lang_en);
      if(check==-61)sg_diagnose_shortcut(g,lang_en);
      pause_result(check);
    } else if(keys&(PAD_CROSS|PAD_TRIANGLE)) {
#if SG_SAFE_RO_BUILD
      scr_clear();
      scr_printf("READ-ONLY TEST BUILD: ALL APA/PFS WRITES DISABLED.\n");
      pause_result(-98);
#else
      if(sg_kelf_check()<0) {pause_result(-69);continue;}
      if(keys&PAD_CROSS) {
        if(!g->cover_available||!g->game_id[0]){pause_result(-30);continue;}
        if(!confirm_apa(g,0))continue;
        scr_clear();scr_printf("INSTALL CORE: %s\n",g->partition);
        pause_result(sg_install_core(g,lang_en));
      }else {
        if(!confirm_apa(g,1))continue;
        scr_clear();scr_printf("XMB REGISTER: %s\n",g->partition);
        pause_result(sg_register_xmb(g,lang_en));
      }
#endif
    }
  }
  padPortClose(0,0);
  padEnd();
  scr_clear();
  return 0;
}
