/* Standalone per-game XMB installer.
 * All target writes are restricted to one NEW PP.<GAMEID> PFS.
 * The existing PP.DVRISO and DVR ISO filesystem are ALWAYS read-only.
 */
#include "sg_installer.h"
#include "sg_exec_probe.h"
#include "sg_kelf_payload.h"
#include "iso_utils.h"
#include "cover_index.h"
#include "sg_policy.h"
#include "sg_metadata.h"
#include "sg_usb_assets.h"
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <unistd.h>
#include <limits.h>
#include <hdd-ioctl.h>
#include <debug.h>
#define NEWLIB_PORT_AWARE
#include <fileXio_rpc.h>
#include <io_common.h>

extern unsigned char osd_launcher[];
extern unsigned int size_osd_launcher;
extern uint32_t sg_kelf_crc_entry;
extern uint32_t sg_kelf_crc_postinit;
extern unsigned int sg_kelf_len_entry;
extern unsigned int sg_kelf_len_postinit;

sg_game sg_games[SG_COUNT];
int sg_count;
static char idx[24576] __attribute__((aligned(64)));
static unsigned char io_buf[4096] __attribute__((aligned(64)));
static int src_mounted, dst_mounted;

static uint32_t crc_update(uint32_t crc,const unsigned char *p,int n) {
  for(int i=0;i<n;i++) {
    crc^=p[i];
    for(int b=0;b<8;b++) crc=(crc>>1) ^ ((crc&1)?0xedb88320u:0u);
  }
  return crc;
}
uint32_t sg_crc_bytes(const void *src,int n) {
  return crc_update(0xffffffffu,(const unsigned char*)src,n)^0xffffffffu;
}
int sg_crc_file(const char *p,uint32_t *sz,uint32_t *hash) {
  int fd=fileXioOpen(p,FIO_O_RDONLY,0);
  if(fd<0) return -1;
  uint32_t got=0,c=0xffffffffu;
  int n;
  while((n=fileXioRead(fd,io_buf,sizeof(io_buf)))>0) {
    if(got>16*1024*1024u-(uint32_t)n){fileXioClose(fd);return -1;}
    got+=(uint32_t)n;
    c=crc_update(c,io_buf,n);
  }
  int closed=fileXioClose(fd);
  if(n<0||closed<0)return -1;
  *sz=got;*hash=c^0xffffffffu;
  return 0;
}
static int match_file(const char *file,const void *expected,size_t len) {
  char full[160];
  if(snprintf(full,sizeof(full),"pfs0:/%s",file)>=(int)sizeof(full))return -1;
  uint32_t got=0,crc=0;
  if(sg_crc_file(full,&got,&crc)<0||got!=len)return -1;
  return crc==sg_crc_bytes(expected,(int)len)?0:-1;
}
static int copy_new(const char *filename,const unsigned char *data,uint32_t bytes) {
  /* Do not write a single byte of a corrupted decoded KELF to PFS. */
  if(!strcmp(filename,"EXECUTE.ELF") && sg_kelf_check()<0)return -69;
  char path[160];
  if(snprintf(path,sizeof(path),"pfs0:/%s",filename)>=(int)sizeof(path))return -1;
  if(bytes==0||bytes>4*1024*1024u)return -1;
  int fd=fileXioOpen(path,FIO_O_WRONLY|FIO_O_CREAT|FIO_O_EXCL,0666);
  if(fd<0)return -1;
  uint32_t pos=0;int result=0;
  while(pos<bytes) {
    int n=bytes-pos>4096?4096:(int)(bytes-pos);
    int w=fileXioWrite(fd,data+pos,n);
    if(w!=n){result=-1;break;}
    pos+=(uint32_t)n;
  }
  if(fileXioClose(fd)<0)result=-1;
  if(result||fileXioSync("pfs0:",FXIO_WAIT)<0)return -1;
  return match_file(filename,data,bytes);
}
static int mount_source(void) {
  if(src_mounted)return -1;
  int fd=fileXioDopen("pfs1:/");
  if(fd>=0){fileXioDclose(fd);return -1;} /* never hijack a mount */
  int rc=fileXioMount("pfs1:",SG_SOURCE_PART,FIO_MT_RDONLY);
  if(rc<0)return -1;
  src_mounted=1;
  return 0;
}
static void unmount_source(void) {
  if(src_mounted){fileXioUmount("pfs1:");src_mounted=0;}
}
/* 0.5 USB-first: the TXT cache remains on the same FAT32 USB drive as
 * the standalone ELF. No mount, read or write to PP.DVRISO is necessary
 * for R1; previous PDIM USB 1.2 DESR_DVR/ files are an optional fallback.
 * A present but invalid top-priority file is rejected, not silently replaced. */
int sg_meta_read_game(const sg_game *game,sg_game_metadata *out) {
  if(!out)return -2;
  memset(out,0,sizeof(*out));
  if(!game || !desr_valid_game_id(game->game_id))return -2;
  char path[96],data[SG_META_MAX_BYTES+1];
  int fd=-1;
  for(unsigned root=0;root<2;root++) {
    if(!sg_usb_asset_path(root,SG_USB_METADATA,game->game_id,
                          path,sizeof(path)))return -2;
    fd=fileXioOpen(path,FIO_O_RDONLY,0);
    if(fd>=0)break;
  }
  if(fd<0)return 0;
  size_t used=0;
  int last=0;
  while(used<sizeof(data)) {
    int n=fileXioRead(fd,data+used,(int)(sizeof(data)-used));
    if(n<=0){last=n;break;}
    used+=(size_t)n;
  }
  int closed=fileXioClose(fd);
  if(last<0 || closed<0)return -3;
  if(used>SG_META_MAX_BYTES)return -2;
  return sg_meta_parse(data,used,game->game_id,out)?1:-2;
}

static int mount_target(const char *part,int rw) {
  char device[56];
  if(dst_mounted||!part||strncmp(part,"PP.",3))return -1;
  int fd=fileXioDopen("pfs0:/");
  if(fd>=0){fileXioDclose(fd);return -1;}
  if(snprintf(device,sizeof(device),"hdd0:%s",part)>=(int)sizeof(device))return -1;
  int rc=fileXioMount("pfs0:",device,rw?FIO_MT_RDWR:FIO_MT_RDONLY);
  if(rc<0)return -1;
  dst_mounted=1;
  return 0;
}
static void unmount_target(void) {
  if(dst_mounted) {
    fileXioSync("pfs0:",FXIO_WAIT);
    fileXioUmount("pfs0:");
    dst_mounted=0;
  }
}
int sg_probe(const sg_game *g,uint32_t *start,uint32_t *sectors) {
  if(!g || !sg_target_matches_identity(g->filename,g->game_id,g->partition))return -1;
  iox_dirent_t item __attribute__((aligned(64)));
  int dd=fileXioDopen("hdd0:");
  if(dd<0)return -1;
  int found=0,legacy=0,got;
  while((got=fileXioDread(dd,&item))>0) {
    item.name[sizeof(item.name)-1]=0;
    if(sg_legacy_partition_for_id(item.name,g->game_id))
      legacy=1; /* Existing old-named shortcut for this serial: no new APA. */
    if(!strcmp(item.name,g->partition)) {
      found++;
      if(start)*start=(uint32_t)item.stat.private_5;
      if(sectors)*sectors=(uint32_t)item.stat.size;
    }
  }
  int close=fileXioDclose(dd);
  if(got<0||close<0||found>1)return -1;
  if(legacy)return -2; /* Prevent duplicate after migration; never write old PP. */
  return found;
}
static int compare_name(const void *pa,const void *pb) {
  const sg_game *a=pa,*b=pb;
  const unsigned char *s=(const unsigned char*)a->filename,
                      *t=(const unsigned char*)b->filename;
  while(*s&&*t){int d=toupper(*s)-toupper(*t);if(d)return d;s++;t++;}
  return (int)*s-(int)*t;
}
static void make_partition(sg_game *g) {
  if(!g || !sg_target_partition(g->filename,g->game_id,
                                g->partition,sizeof(g->partition)))
    if(g)g->partition[0]=0;
}
/* USB-first ART: mass0:/PDIM_XMB, then existing PDIM USB 1.2
 * mass0:/DESR_DVR, then optional PP.DVRISO ART (read-only fallback).
 * A present USB file is preferred even if corrupt: full PNG decode in
 * preflight/install will then fail CLOSED before APA creation. */
static int sg_cover_source_path(const char *id,char *out,size_t cap) {
  char candidate[96];
  if(!out||!cap)return 0;
  out[0]=0;
  if(!desr_valid_game_id(id))return 0;
  for(unsigned root=0;root<2;root++) {
    if(!sg_usb_asset_path(root,SG_USB_COVER,id,candidate,sizeof(candidate)))
      return 0;
    int fd=fileXioOpen(candidate,FIO_O_RDONLY,0);
    if(fd>=0) {
      fileXioClose(fd);
      size_t n=strlen(candidate);
      if(n>=cap)return 0;
      memcpy(out,candidate,n+1);
      return 1;
    }
  }
  if(src_mounted) {
    int n=snprintf(candidate,sizeof(candidate),"pfs1:/ART/%s_COV.png",id);
    if(n>0 && (size_t)n<sizeof(candidate)) {
      int fd=fileXioOpen(candidate,FIO_O_RDONLY,0);
      if(fd>=0) {
        fileXioClose(fd);
        if((size_t)n>=cap)return 0;
        memcpy(out,candidate,(size_t)n+1);
        return 1;
      }
    }
  }
  return 0;
}
static int is_png(const char *id) {
  char p[96];
  if(!sg_cover_source_path(id,p,sizeof(p)))return 0;
  int fd=fileXioOpen(p,FIO_O_RDONLY,0);
  if(fd<0)return 0;
  unsigned char sig[8];
  int n=fileXioRead(fd,sig,8);
  int closed=fileXioClose(fd);
  static const unsigned char magic[8]={137,80,78,71,13,10,26,10};
  return closed>=0 && n==8 && !memcmp(sig,magic,8);
}
/* Only trust exact ISO-filename matches; never infer IDs from names.
 * Same PSXCOV1 and PSXCOVSCAN1 formats used by the hardware-tested PDIM.
 * A cover may exist even if the last scan report said NO_ART. */
static int read_metadata_file(const char *path, char *out,size_t cap) {
  int fd=fileXioOpen(path,FIO_O_RDONLY,0);
  if(fd<0)return -1;
  size_t used=0;
  while(used<cap-1) {
    int n=fileXioRead(fd,out+used,(int)(cap-1-used));
    if(n<0){fileXioClose(fd);return -1;}
    if(n==0)break;
    used+=(size_t)n;
  }
  unsigned char extra;
  int overflow=(used==cap-1)?fileXioRead(fd,&extra,1):0;
  int closed=fileXioClose(fd);
  if(closed<0 || overflow!=0 || used>=cap-1)return -1;
  out[used]=0;
  return (int)used;
}
static void set_game_id(const char *filename,const char *id,int source) {
  if(!desr_valid_game_id(id))return;
  for(int i=0;i<sg_count;i++) {
    sg_game *g=&sg_games[i];
    if(g->game_id[0]||strcmp(g->filename,filename))continue;
    memcpy(g->game_id,id,SG_ID);
    g->id_source=source;
    g->cover_available=is_png(id);
    if(g->cover_available)make_partition(g);
    break;
  }
}
static void parse_cover_index(const char *name,int source) {
  int size=read_metadata_file(name,idx,sizeof(idx));
  if(size<8 || memcmp(idx,"PSXCOV1\n",8))return;
  char *p=idx+8,*end=idx+size;
  while(p<end) {
    char *nl=memchr(p,'\n',(size_t)(end-p));
    if(!nl)break;
    *nl=0;
    char filename[DESR_FILENAME_CAP];
    desr_cover_entry entry;
    if(desr_cover_parse(p,filename,&entry) && !strcmp(entry.ext,"png"))
      set_game_id(filename,entry.game_id,source);
    p=nl+1;
  }
}
static void parse_scan_report(const char *name) {
  int size=read_metadata_file(name,idx,sizeof(idx));
  static const char header[]="PSXCOVSCAN1\n";
  if(size<(int)sizeof(header)-1 ||
     memcmp(idx,header,sizeof(header)-1))return;
  char *p=idx+sizeof(header)-1,*end=idx+size;
  while(p<end) {
    char *nl=memchr(p,'\n',(size_t)(end-p));
    if(!nl)break;
    *nl=0;
    char *status=strchr(p,'\t');
    if(!status){p=nl+1;continue;}
    *status++=0;
    char *id=strchr(status,'\t');
    if(!id){p=nl+1;continue;}
    *id++=0;
    if(!strcmp(status,"NO_ART") || !strcmp(status,"NO_ART_EXE") ||
       !strcmp(status,"FOUND_PNG") || !strcmp(status,"FOUND_PNG_EXE") ||
       !strcmp(status,"FOUND_JPG") || !strcmp(status,"FOUND_JPG_EXE"))
      set_game_id(p,id,SG_ID_SOURCE_SCAN_LOG);
    p=nl+1;
  }
}
int sg_resolve_selected(sg_game *g) {
  if(!g)return -30;
  if(g->game_id[0])return 0;
  char id[SG_ID]={0};
  int rc=sg_probe_iso_id(g->filename,id);
  if(rc<0)return -62;
  if(rc==2)return -66;
  if(rc!=1||!desr_valid_game_id(id))return -67;
  int mounted=mount_source()==0; /* optional HDD ART fallback only */
  int cover=is_png(id);
  if(mounted)unmount_source();
  if(!cover)return -30; /* USB ART can be supplied without touching PP.DVRISO. */
  memcpy(g->game_id,id,SG_ID);
  g->id_source=SG_ID_SOURCE_ISO;
  g->cover_available=1;
  make_partition(g);
  if(!g->partition[0])return -65;
  for(int i=0;i<sg_count;i++) {
    if(&sg_games[i]!=g && sg_games[i].partition[0] &&
       !strcmp(g->partition,sg_games[i].partition)) {
      g->partition[0]=0;
      return -65;
    }
  }
  return 0;
}
int sg_scan(void) {
  iox_dirent_t ent __attribute__((aligned(64)));
  int dd=fileXioDopen("dvr_pfs0:/ISO/");
  if(dd<0)return -10;
  memset(sg_games,0,sizeof(sg_games));sg_count=0;
  int n;
  while((n=fileXioDread(dd,&ent))>0) {
    ent.name[sizeof(ent.name)-1]=0;
    if(!desr_filename_is_safe(ent.name)||sg_count>=SG_COUNT)continue;
    strncpy(sg_games[sg_count].filename,ent.name,SG_NAME-1);
    sg_count++;
  }
  int closed=fileXioDclose(dd);
  if(n<0||closed<0)return -10;
  qsort(sg_games,sg_count,sizeof(sg_games[0]),compare_name);
  /* Read USB indexes first. These are the same PSXCOV1/PSXCOVSCAN1
   * files as PDIM, kept alongside our ELF on FAT32 USB. */
  for(unsigned root=0;root<2;root++) {
    char path[96];
    if(sg_usb_asset_path(root,SG_USB_INDEX,NULL,path,sizeof(path)))
      parse_cover_index(path,SG_ID_SOURCE_INDEX);
    if(sg_usb_asset_path(root,SG_USB_BACKUP,NULL,path,sizeof(path)))
      parse_cover_index(path,SG_ID_SOURCE_BACKUP);
    if(sg_usb_asset_path(root,SG_USB_SCAN_LOG,NULL,path,sizeof(path)))
      parse_scan_report(path);
  }
  /* Existing 0.4 HDD indexes remain an optional read-only fallback.
   * If PP.DVRISO cannot be mounted, USB scan/metadata still works. */
  if(mount_source()==0) {
    parse_cover_index("pfs1:/COVERS.IDX",SG_ID_SOURCE_INDEX);
    parse_cover_index("pfs1:/COVERS.BAK",SG_ID_SOURCE_BACKUP);
    parse_scan_report("pfs1:/COVER_SCAN.LOG");
    /* An ISO can be indexed on USB while its ART still lives on HDD.
     * Re-evaluate only after the optional PFS mount is available. */
    for(int i=0;i<sg_count;i++)if(sg_games[i].game_id[0]) {
      sg_game *g=&sg_games[i];
      g->cover_available=is_png(g->game_id);
      if(g->cover_available)make_partition(g);
    }
    unmount_source();
  }
  /* The new name uses only Game ID, regardless of the ISO filename.
   * Two different ISO files with the same ID share one APA name, so
   * reject ALL entries with a conflicting target rather than overwrite. */
  unsigned char conflict[SG_COUNT]={0};
  for(int i=0;i<sg_count;i++)if(sg_games[i].partition[0]) {
    for(int j=i+1;j<sg_count;j++)if(sg_games[j].partition[0] &&
         !strcmp(sg_games[i].partition,sg_games[j].partition))
      conflict[i]=conflict[j]=1;
  }
  for(int i=0;i<sg_count;i++)if(conflict[i])sg_games[i].partition[0]=0;
  return sg_count;
}
static int match_embedded(const char *name,const unsigned char *buf,uint32_t sz) {
  return match_file(name,buf,sz);
}
void sg_build_boot(const sg_game *g,int lang,char *out,size_t cap) {
  snprintf(out,cap,"path=hdd0:PP.DVRISO:pfs:/%s\narg=-bsd=dvr\narg=-dvd=dvr_pfs0:/ISO/%s\n%sarg=-dev9=NICHDD\n#PAD\n",
     lang?"neutrino_hdd_lang.elf":"neutrino_hdd.elf",
     g->filename,lang?"arg=-cfg=osdlang\narg=-osdlang=en\n":"");
}
void sg_build_execute(const sg_game *g,char *out,size_t cap) {
  snprintf(out,cap,"path=hdd0:%s:pfs:/BOOT.ELF\narg=hdd0:%s/BOOT.CNF\narg=-dev9=NICHDD\n#PAD\n",g->partition,g->partition);
}
void sg_build_info(const sg_game *g,char *out,size_t cap) {
  char title[112]={0};strncpy(title,g->filename,sizeof(title)-1);
  size_t l=strlen(title);
  if(l>=4 && !strcasecmp(title+l-4,".iso"))title[l-4]=0;
  snprintf(out,cap,"title = %s\ntitle_id = %s\ntitle_sub_id = 0\nrelease_date = 0\n"
    "developer_id = Unknown\npublisher_id = Unknown\nnote = DVR ISO game shortcut\n"
    "image_topviewflag = 0\nimage_type = 0\nimage_count = 1\n"
    "image_viewsec = 600\ncopyright_viewflag = 0\ncopyright_imgcount = 0\n"
    "genre = Unknown\nparental_lock = 1\neffective_date = 0\nexpire_date = 0\n"
    "area = 0\nviolence_flag = 0\ncontent_type = 255\ncontent_subtype = 0\n",title,g->game_id);
}
void sg_build_sys(char *out,size_t cap) {
  snprintf(out,cap,"BOOT2 = pfs:/EXECUTE.ELF\nVER = 1.00\nVMODE = NTSC\nHDDUNITPOWER = NICHDD\n");
}
void sg_build_icon(const sg_game *g,char *out,size_t cap) {
  char title[12]={0};
  int n=0;for(const unsigned char *p=(const unsigned char*)g->filename;*p && n<11;p++){
    if(*p=='.')break;
    if(*p=='\n'||*p=='\r'||*p=='=')break;
    title[n++]=(char)*p;
  }
  snprintf(out,cap,"PS2X\ntitle0=%s\ntitle1=PS2\nbgcola=0\nbgcol0=0,0,0\n"
    "bgcol1=0,0,0\nbgcol2=0,0,0\nbgcol3=0,0,0\nlightdir0=1.0,-1.0,1.0\n"
    "lightdir1=-1.0,1.0,-1.0\nlightdir2=0.0,0.0,0.0\n"
    "lightcolamb=64,64,64\nlightcol0=64,64,64\nlightcol1=16,16,16\n"
    "lightcol2=0,0,0\nuninstallmes0=Delete shortcut?\n"
    "uninstallmes1=ISO remains on DVR.\nuninstallmes2=\n",title);
}
static int file_matches(const char *name,const char *text) {
  return match_file(name,text,strlen(text));
}
int sg_verify_mounted(const sg_game *g,int lang) {
  if(sg_kelf_check()<0)return -69;
  char boot[512],exe[256],info[1024],mark[512],parsed[512];
  sg_build_boot(g,lang,boot,sizeof(boot));
  sg_build_execute(g,exe,sizeof(exe));
  sg_build_info(g,info,sizeof(info));
  if(match_embedded("BOOT.ELF",osd_launcher,size_osd_launcher)<0 ||
     match_embedded("EXECUTE.ELF",execute_kelf,size_execute_kelf)<0 ||
     file_matches("BOOT.CNF",boot)<0 ||
     file_matches("EXECUTE.CNF",exe)<0 ||
     file_matches("res/info.sys",info)<0) return -61;
  int fd=fileXioOpen("pfs0:/SHORTCUT.ID",FIO_O_RDONLY,0);
  if(fd<0)return -61;
  int n=fileXioRead(fd,mark,sizeof(mark)-1),close=fileXioClose(fd);
  if(n<=0||n>=(int)sizeof(mark)-1||close<0)return -61;
  mark[n]=0;
  char part[SG_PART],iso[SG_NAME],id[SG_ID];
  unsigned lang_found=3,crc1=0,crc2=0,bytes1=0,bytes2=0;
  if(sscanf(mark,"PDIMXMB1\nPART=%31[^\n]\nISO=%127[^\n]\nID=%11[^\n]\nLANG=%u\nPNG1=%x,%u\nPNG2=%x,%u\nEND\n",
     part,iso,id,&lang_found,&crc1,&bytes1,&crc2,&bytes2)!=8)return -61;
  if(strcmp(part,g->partition)||strcmp(iso,g->filename)||strcmp(id,g->game_id)||lang_found!=(unsigned)lang)return -61;
  snprintf(parsed,sizeof(parsed),"PDIMXMB1\nPART=%s\nISO=%s\nID=%s\nLANG=%u\nPNG1=%08X,%u\nPNG2=%08X,%u\nEND\n",
       part,iso,id,lang_found,crc1,bytes1,crc2,bytes2);
  if(strcmp(mark,parsed))return -61;
  uint32_t bytes=0,crc=0;
  if(sg_crc_file("pfs0:/res/jkt_001.png",&bytes,&crc)<0||bytes!=bytes1||crc!=crc1)return -61;
  if(sg_crc_file("pfs0:/res/jkt_002.png",&bytes,&crc)<0||bytes!=bytes2||crc!=crc2)return -61;
  return 0;
}
int sg_validate_payload(const sg_game *g,int lang,uint32_t *start,uint32_t *sectors) {
  int exist=sg_probe(g,start,sectors);
  if(exist!=1)return exist==0?-51:(exist==-2?-68:-50);
  if(!sg_lba28_target_ok(*start,*sectors))return -50;
  if(mount_target(g->partition,0)<0)return -52;
  int rc=sg_verify_mounted(g,lang);
  unmount_target();
  return rc;
}
int sg_preflight(const sg_game *g,int lang) {
  /* A SQUARE PASS for a new target is safe to trust only if the
   * reconstructed signed KELF is exactly the official pinned original. */
  if(sg_kelf_check()<0)return -69;
  if(!g || !g->cover_available ||
     !sg_target_matches_identity(g->filename,g->game_id,g->partition))return -30;
  /* COVERS.IDX may be stale after someone replaces an ISO with a file
   * of the same name. Compare the LIVE ISO boot ID read-only. */
  int iso=sg_check_iso_id(g);
  if(iso<0)return iso==SG_ISO_ID_MISMATCH?-63:-62;
  if(iso!=SG_ISO_ID_MATCH && g->id_source==SG_ID_SOURCE_ISO)
    return -62; /* a newly discovered ID requires a repeatable ISO probe */
  int rc=sg_probe(g,NULL,NULL);
  if(rc<0)return rc==-2?-68:-50;
  if(rc==0) {
    /* Preflight must reject a damaged/unexpected source cover BEFORE APA
     * creation. The normalized PDIM HTTPS output is exactly 140x200. */
    int mounted=mount_source()==0; /* optional local HDD ART only */
    char art[96];
    int located=sg_cover_source_path(g->game_id,art,sizeof(art));
    int png=located?sg_png_validate_source(art):-1;
    if(mounted)unmount_source();
    return png<0?-64:(iso==SG_ISO_ID_MATCH?0:
                        iso==SG_ISO_ID_INDEX_READER?5:3);
  }
  uint32_t start=0,sectors=0;
  rc=sg_validate_payload(g,lang,&start,&sectors);
  if(rc==-61) {
    /* v0.1 stored a per-game fixed language in BOOT.CNF/SHORTCUT.ID.
     * v0.3 always defaults menu to SYSTEM, so a working ENGLISH shortcut
     * must not be reported as corrupt just because SELECT differs.
     * Read-only verification against the alternative language only. */
    uint32_t alternate_start=0,alternate_sectors=0;
    int alternate=sg_validate_payload(g,1-lang,
                                     &alternate_start,&alternate_sectors);
    if(alternate==0 && alternate_start==start &&
       alternate_sectors==sectors)
      return lang?6:7; /* 6=installed SYSTEM, 7=installed ENGLISH */
  }
  if(rc<0)return rc;
  return iso==SG_ISO_ID_MATCH?1:
         iso==SG_ISO_ID_INDEX_READER?4:2;
}
int sg_png_make_pair(const char *src,uint32_t *crc1,uint32_t *len1,uint32_t *crc2,uint32_t *len2);
int sg_install_core(const sg_game *g,int lang) {
  /* Verify official compressed source and decoded RAM BEFORE APA creation. */
  if(sg_kelf_check()<0)return -69;
  if(!g || !g->cover_available ||
     !sg_target_matches_identity(g->filename,g->game_id,g->partition))return -30;
  /* Both checks happen before the first APA write. */
  int iso=sg_check_iso_id(g);
  if(iso<0)return iso==SG_ISO_ID_MISMATCH?-63:-62;
  if(iso!=SG_ISO_ID_MATCH && g->id_source==SG_ID_SOURCE_ISO)
    return -62;
  int target=sg_probe(g,NULL,NULL);
  if(target!=0)return target==-2?-68:-50; /* existing/legacy target never modified */
  /* Require an intact source ART PNG and Neutrino before any APA change. */
  if(mount_source()<0)return -11;
  char src[100];
  if(!sg_cover_source_path(g->game_id,src,sizeof(src))) {
    unmount_source();return -30;
  }
  uint32_t source_size=0,source_crc=0;
  if(sg_crc_file(src,&source_size,&source_crc)<0||source_size<64||source_size>2000000u) {
    unmount_source();return -30;
  }
  /* Only create the new APA partition if the image fully decodes.
   * Otherwise damaged artwork would leave an unnecessary partial PFS. */
  if(sg_png_validate_source(src)<0) {
    unmount_source();return -64;
  }
  int fd=fileXioOpen("pfs1:/neutrino_hdd.elf",FIO_O_RDONLY,0);
  if(fd<0){unmount_source();return -30;}fileXioClose(fd);
  fd=fileXioOpen("pfs1:/neutrino_hdd_lang.elf",FIO_O_RDONLY,0);
  if(fd<0){unmount_source();return -30;}fileXioClose(fd);
  char dev[80],spec[100];
  snprintf(dev,sizeof(dev),"hdd0:%s",g->partition);
  snprintf(spec,sizeof(spec),"hdd0:%s,,,128M,PFS",g->partition);
  /* Conservative 128 GiB capacity check (does not guarantee free space). */
  int dd=fileXioDopen("hdd0:");
  if(dd<0){unmount_source();return -50;}
  iox_dirent_t item __attribute__((aligned(64)));
  uint64_t max_end=0;int n;
  while((n=fileXioDread(dd,&item))>0) {
    uint64_t end=(uint64_t)(uint32_t)item.stat.private_5+(uint32_t)item.stat.size;
    if(end>max_end)max_end=end;
  }
  int close=fileXioDclose(dd);
  if(n<0||close<0||!max_end||max_end+SG_SECTORS>SG_LBA28_LIMIT) {
    unmount_source();return -50;
  }
  /* Repeat integrity AND name uniqueness immediately before the first
   * irreversible APA allocation. Legacy PP.* partitions stay untouched. */
  if(sg_kelf_check()<0){unmount_source();return -69;}
  target=sg_probe(g,NULL,NULL);
  if(target!=0){unmount_source();return target==-2?-68:-50;}
  /* This is the FIRST write. From here a failure leaves a partial target. */
  fd=fileXioOpen(spec,FIO_O_RDWR|FIO_O_CREAT,0);
  if(fd<0){unmount_source();return -53;}
  if(fileXioClose(fd)<0){unmount_source();return -53;}
  uint32_t start=0,sectors=0;
  if(sg_probe(g,&start,&sectors)!=1 ||
     !sg_lba28_target_ok(start,sectors)){
    unmount_source();return -50;
  }
  int zone=8192;
  if(fileXioFormat("pfs:",dev,(const char*)&zone,sizeof(zone))<0){unmount_source();return -54;}
  if(mount_target(g->partition,1)<0){unmount_source();return -52;}
  char boot[512],exe[256],info[1024];
  sg_build_boot(g,lang,boot,sizeof(boot));
  sg_build_execute(g,exe,sizeof(exe));
  sg_build_info(g,info,sizeof(info));
  int rc=0;
  if(copy_new("EXECUTE.ELF",execute_kelf,size_execute_kelf)<0||
     copy_new("BOOT.ELF",osd_launcher,size_osd_launcher)<0||
     copy_new("EXECUTE.CNF",(const unsigned char*)exe,strlen(exe))<0||
     copy_new("BOOT.CNF",(const unsigned char*)boot,strlen(boot))<0)rc=-55;
  if(!rc&&fileXioMkdir("pfs0:/res",0777)<0)rc=-55;
  if(!rc&&copy_new("res/info.sys",(const unsigned char*)info,strlen(info))<0)rc=-55;
  uint32_t a=0,b=0,c=0,d=0;
  if(!rc&&sg_png_make_pair(src,&a,&b,&c,&d)<0)rc=-56;
  if(!rc) {
    char marker[512];
    snprintf(marker,sizeof(marker),"PDIMXMB1\nPART=%s\nISO=%s\nID=%s\nLANG=%d\nPNG1=%08X,%u\nPNG2=%08X,%u\nEND\n",
         g->partition,g->filename,g->game_id,lang,(unsigned)a,(unsigned)b,(unsigned)c,(unsigned)d);
    if(copy_new("SHORTCUT.ID",(const unsigned char*)marker,strlen(marker))<0)rc=-55;
  }
  if(!rc)rc=sg_verify_mounted(g,lang);
  unmount_target();
  unmount_source();
  return rc;
}
const char *sg_error(int rc) {
  switch(rc){
    case 0:return "OK: new safe target or installed and verified";
    case 1:return "EXISTING SHORTCUT FILES VERIFIED";
    case -10:return "DVR ISO DIRECTORY CANNOT BE READ";
    case -11:return "PP.DVRISO READ-ONLY MOUNT ERROR";
    case -30:return "MISSING GAME ID OR PNG; DOWNLOAD IN PDIM HTTPS";
    case -50:return "TARGET PARTITION EXISTS/UNSAFE - NO OVERWRITE";
    case -51:return "TARGET PARTITION DOES NOT EXIST";
    case -52:return "PFS MOUNT ERROR";
    case -53:return "CREATE PARTITION FAILED - CHECK APA MANUALLY";
    case -54:return "NEW PFS FORMAT FAILED - DO NOT DELETE BLINDLY";
    case -55:return "COPY/VERIFY FAILED - LEAVE PARTITION FOR INSPECTION";
    case -56:return "PNG8 CONVERSION FAILED - PARTIAL PARTITION";
    case -61:return "SHORTCUT.ID OR PAYLOAD CRC MISMATCH";
    case -62:return "ISO READ ERROR - CANNOT VERIFY LIVE GAME";
    case -63:return "ISO ID DIFFERS FROM COVERS.IDX - ABORT";
    case -64:return "ART PNG INVALID - NO PARTITION CREATED";
    case -65:return "DUPLICATE OR UNSAFE XMB PARTITION NAME";
    case -66:return "ISO ID SCAN UNSUPPORTED; NEED COVERS.IDX";
    case -67:return "ISO GAME ID NOT FOUND; NEED PDIM ART INDEX";
    case -68:return "OLD-NAME SHORTCUT EXISTS FOR THIS GAME ID - NO NEW APA";
    case -69:return "OFFICIAL KELF CRC/SOURCE INVALID - APA WRITES BLOCKED";
    case -70:return "XMB HEADER IS FOREIGN / INVALID";
    case -71:return "XMB RAW SECTOR WRITE/VERIFY ERROR";
    case -72:return "XMB TARGET IDENTITY CHANGED";
    default:return "UNKNOWN ERROR; NEVER FORMAT SONY SYSTEM HDD";
  }
}

/* Extra SQUARE diagnostics. Deliberately independent of the strict
 * sg_verify_mounted() contract used by XMB registration. No writes.
 * A partially installed partition or a changed info.sys can still boot,
 * but strict integrity must report precisely which file differs.
 */
void sg_diagnose_shortcut(const sg_game *g,int lang) {
  if(!g||!g->partition[0])return;
  uint32_t start=0,sectors=0;
  if(sg_probe(g,&start,&sectors)!=1||sectors!=SG_SECTORS) {
    scr_printf("DIAG: TARGET PARTITION NOT VERIFIED\n");
    return;
  }
  if(mount_target(g->partition,0)<0) {
    scr_printf("DIAG: CANNOT READ-ONLY MOUNT TARGET\n");
    return;
  }
  int errors=0;
  char boot[512],other[512],exe[256],info[1024];
  sg_build_boot(g,lang,boot,sizeof(boot));
  sg_build_boot(g,!lang,other,sizeof(other));
  sg_build_execute(g,exe,sizeof(exe));
  sg_build_info(g,info,sizeof(info));
  if(match_embedded("BOOT.ELF",osd_launcher,size_osd_launcher)<0) {
    scr_printf("DIAG: BOOT.ELF MISSING/DIFFERENT\n");errors++;
  }
  sg_exec_probe kelf={0};
  if(sg_probe_execute(execute_kelf,size_execute_kelf,&kelf)<0){
    scr_printf("DIAG: EXECUTE.ELF PROBE INTERNAL ERROR\n");errors++;
  } else if(kelf.status!=SG_EXEC_IDENTICAL || kelf.repeat_error ||
             (kelf.repeat_complete && !kelf.repeat_stable) ||
             kelf.expected_crc!=SG_KELF_PINNED_CRC ||
             kelf.expected_size!=SG_KELF_PINNED_SIZE) {
    errors++;
    if(kelf.status==SG_EXEC_IDENTICAL && kelf.repeat_complete && !kelf.repeat_stable)
      scr_printf("DIAG: KELF FIRST READ OK, REPEAT UNSTABLE\n");
    if(kelf.expected_size!=SG_KELF_PINNED_SIZE ||
       kelf.expected_crc!=SG_KELF_PINNED_CRC)
      scr_printf("DIAG: IN-MEMORY KELF REFERENCE DIFFERS FROM OFFICIAL\n");
    if(kelf.status==SG_EXEC_MISSING)
      scr_printf("DIAG: EXECUTE.ELF MISSING (DIR VERIFIED)\n");
    else if(kelf.status==SG_EXEC_DIR_ERROR)
      scr_printf("DIAG: EXECUTE.ELF DIRECTORY READ ERROR\n");
    else if(kelf.status==SG_EXEC_OPEN_ERROR)
      scr_printf("DIAG: EXECUTE.ELF FILE OPEN ERROR\n");
    else if(kelf.status==SG_EXEC_READ_ERROR)
      scr_printf("DIAG: EXECUTE.ELF FILE READ ERROR\n");
    else if(kelf.status==SG_EXEC_SIZE_DIFF)
      scr_printf("DIAG: EXECUTE.ELF SIZE MISMATCH\n");
    else if(kelf.status==SG_EXEC_CRC_DIFF)
      scr_printf("DIAG: EXECUTE.ELF CRC MISMATCH\n");
    scr_printf("KELF OFFICIAL: SIZE=%lu CRC=%08lX\n",
       (unsigned long)SG_KELF_PINNED_SIZE,(unsigned long)SG_KELF_PINNED_CRC);
    scr_printf("KELF ZSOURCE: SIZE=%lu CRC=%08lX\n",
       (unsigned long)sg_kelf_len_entry,(unsigned long)sg_kelf_crc_entry);
    scr_printf("KELF EE DECODED: SIZE=%lu CRC=%08lX\n",
       (unsigned long)sg_kelf_len_postinit,(unsigned long)sg_kelf_crc_postinit);
    scr_printf("KELF EE CURRENT: SIZE=%lu CRC=%08lX\n",
       (unsigned long)kelf.expected_size,(unsigned long)kelf.expected_crc);
    if(kelf.actual_complete)
      scr_printf("KELF ACTUAL: SIZE=%lu CRC=%08lX\n",
         (unsigned long)kelf.actual_size,(unsigned long)kelf.actual_crc);
    else if(kelf.status==SG_EXEC_READ_ERROR)
      scr_printf("KELF READ: %lu bytes before failure\n",
         (unsigned long)kelf.actual_size);
    if(kelf.first_difference_valid && kelf.actual_complete)
      scr_printf("KELF DIFF: OFFSET=%08lX BYTES=%lu\n",
        (unsigned long)kelf.first_difference,
        (unsigned long)kelf.different_bytes);
    if(kelf.repeat_complete) {
      scr_printf("KELF READ2: SIZE=%lu CRC=%08lX\n",
        (unsigned long)kelf.repeat_size,(unsigned long)kelf.repeat_crc);
      scr_printf("KELF REPEAT: %s\n",
         kelf.repeat_stable?"STABLE":"UNSTABLE");
    }else if(kelf.repeat_error)
      scr_printf("KELF REPEAT: READ ERROR\n");
    if(kelf.status==SG_EXEC_SIZE_DIFF||kelf.status==SG_EXEC_CRC_DIFF)
      scr_printf("DIAG: KELF BYTES DIFFER; VALIDITY NOT PROVEN\n");
  }
  if(file_matches("BOOT.CNF",boot)<0) {
    scr_printf(file_matches("BOOT.CNF",other)==0?
       "DIAG: BOOT.CNF MATCHES OTHER LANGUAGE\n":
       "DIAG: BOOT.CNF MISSING/DIFFERENT\n");
    errors++;
  }
  if(file_matches("EXECUTE.CNF",exe)<0) {
    scr_printf("DIAG: EXECUTE.CNF MISSING/DIFFERENT\n");errors++;
  }
  if(file_matches("res/info.sys",info)<0) {
    scr_printf("DIAG: res/info.sys MISSING/DIFFERENT\n");errors++;
  }
  char mark[512];
  int fd=fileXioOpen("pfs0:/SHORTCUT.ID",FIO_O_RDONLY,0);
  if(fd<0) {
    scr_printf("DIAG: SHORTCUT.ID MISSING\n");errors++;
  } else {
    int used=0,n;
    while(used<(int)sizeof(mark)-1 &&
          (n=fileXioRead(fd,mark+used,(int)sizeof(mark)-1-used))>0)
      used+=n;
    int closed=fileXioClose(fd);
    if(used<=0||used>=(int)sizeof(mark)-1||n<0||closed<0) {
      scr_printf("DIAG: SHORTCUT.ID READ ERROR\n");errors++;
    } else {
      mark[used]=0;
      char part[SG_PART]={0},iso[SG_NAME]={0},id[SG_ID]={0};
      unsigned language=99,hash1=0,bytes1=0,hash2=0,bytes2=0;
      int num=sscanf(mark,
         "PDIMXMB1\nPART=%31[^\n]\nISO=%127[^\n]\nID=%11[^\n]\n"
         "LANG=%u\nPNG1=%x,%u\nPNG2=%x,%u\nEND\n",
         part,iso,id,&language,&hash1,&bytes1,&hash2,&bytes2);
      if(num!=8) {
        scr_printf("DIAG: SHORTCUT.ID FORMAT INVALID\n");errors++;
      } else {
        if(strcmp(part,g->partition)||strcmp(iso,g->filename)||
           strcmp(id,g->game_id)){
          scr_printf("DIAG: SHORTCUT.ID PART/ISO/GAME ID DIFFER\n");
          errors++;
        }
        if(language!=(unsigned)lang) {
          scr_printf("DIAG: INSTALLED LANG %s; MENU %s\n",
             language==0?"SYSTEM":language==1?"ENGLISH":"INVALID",
             lang?"ENGLISH":"SYSTEM");
          errors++;
        }
        uint32_t got=0,crc=0;
        if(sg_crc_file("pfs0:/res/jkt_001.png",&got,&crc)<0||
           got!=(uint32_t)bytes1||crc!=(uint32_t)hash1) {
          scr_printf("DIAG: jkt_001.png SIZE/CRC DIFFER\n");errors++;
        }
        if(sg_crc_file("pfs0:/res/jkt_002.png",&got,&crc)<0||
           got!=(uint32_t)bytes2||crc!=(uint32_t)hash2) {
          scr_printf("DIAG: jkt_002.png SIZE/CRC DIFFER\n");errors++;
        }
      }
    }
  }
  if(errors==0)
    scr_printf("DIAG: ALL COMPONENT CHECKS PASS; VERIFY MARKER\n");
  unmount_target(); /* read-only target; no fileXioWrite */
}
