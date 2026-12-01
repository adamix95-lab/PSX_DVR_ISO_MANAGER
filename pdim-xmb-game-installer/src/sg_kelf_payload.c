/* Protected KELF source for Sony PSX XMB installer.
 *
 * Prior 0.1–0.3.4: bin2c generated a 2 MiB mutable .data array. Physical
 * DESR showed its CRC was changed already at the start of main(). v0.4
 * embeds the verified 190 KiB zlib blob in CONST .rodata, then inflates
 * the complete original into .bss AFTER IOP and controller initialization.
 *
 * Both embedded source and decoded KELF are compared with fixed CRC/size.
 * On any mismatch all APA creation and XMB header writes must be refused.
 * This module itself NEVER touches filesystems or APA.
 */
#include "sg_kelf_payload.h"
#include <stdint.h>
#include <string.h>
#include <zlib.h>
#ifdef _EE
#include <kernel.h>
#endif

extern const unsigned char execute_kelf_z[];
extern const unsigned int size_execute_kelf_z;
extern const uint32_t crc_execute_kelf_z;

/* Not present in the file-backed .data section of the EE ELF. */
__attribute__((aligned(64)))
unsigned char execute_kelf[SG_KELF_OFFICIAL_SIZE];
unsigned int size_execute_kelf = SG_KELF_OFFICIAL_SIZE;
static int prepared;

static uint32_t calc_crc(const unsigned char *src, unsigned len) {
  /* zlib's CRC-32 is independently pinned against Python zlib in CI. */
  return (uint32_t)crc32(0L,src,len);
}
unsigned sg_kelf_compressed_size(void) {
  return size_execute_kelf_z;
}
uint32_t sg_kelf_compressed_expected_crc(void) {
  return crc_execute_kelf_z;
}
uint32_t sg_kelf_compressed_crc(void) {
  if(size_execute_kelf_z>SG_KELF_SOURCE_MAX)return 0;
  return calc_crc(execute_kelf_z,size_execute_kelf_z);
}
int sg_kelf_prepare(void) {
  prepared=0;
  if(size_execute_kelf_z<1024u || size_execute_kelf_z>SG_KELF_SOURCE_MAX ||
     sg_kelf_compressed_crc()!=crc_execute_kelf_z) return -1;
  uLongf out_len=SG_KELF_OFFICIAL_SIZE;
  int rc=uncompress(execute_kelf,&out_len,
                    execute_kelf_z,(uLong)size_execute_kelf_z);
  if(rc!=Z_OK || out_len!=SG_KELF_OFFICIAL_SIZE ||
     calc_crc(execute_kelf,SG_KELF_OFFICIAL_SIZE)!=SG_KELF_OFFICIAL_CRC) {
    memset(execute_kelf,0,SG_KELF_OFFICIAL_SIZE);
    return -2;
  }
#ifdef _EE
  /* The following fileXio RPC transfers may DMA from this EE buffer. */
  FlushCache(0);
#endif
  prepared=1;
  return 0;
}
int sg_kelf_check(void) {
  return prepared &&
         size_execute_kelf==SG_KELF_OFFICIAL_SIZE &&
         size_execute_kelf_z>=1024u &&
         size_execute_kelf_z<=SG_KELF_SOURCE_MAX &&
         sg_kelf_compressed_crc()==crc_execute_kelf_z &&
         calc_crc(execute_kelf,SG_KELF_OFFICIAL_SIZE)==SG_KELF_OFFICIAL_CRC
       ? 0:-1;
}
int sg_kelf_is_prepared(void){return prepared;}
