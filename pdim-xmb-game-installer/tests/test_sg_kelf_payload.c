/* Host regression: decompressed KELF source is pinned byte-for-byte, and
 * the v0.4 write gate fails closed on RAM corruption.
 * Generated source uses real PDIM v1.2 KELF, not a synthetic file.
 */
#include "sg_kelf_payload.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
extern const unsigned char execute_kelf_z[];
int main(void) {
  assert(sg_kelf_is_prepared()==0);
  assert(sg_kelf_check()!=0);
  assert(sg_kelf_compressed_size()>1024);
  assert(sg_kelf_compressed_size()<SG_KELF_SOURCE_MAX);
  assert(sg_kelf_compressed_crc()==sg_kelf_compressed_expected_crc());
  assert(sg_kelf_prepare()==0);
  assert(sg_kelf_is_prepared());
  assert(sg_kelf_check()==0);
  assert(size_execute_kelf==SG_KELF_OFFICIAL_SIZE);
  /* Simulate the 8-byte corruption observed in old writable EE .data. */
  execute_kelf[0x000EC860]^=0x5a;
  assert(sg_kelf_check()!=0);
  assert(sg_kelf_prepare()==0);
  assert(sg_kelf_check()==0);
  puts("PASS: compressed .rodata source, post-init inflate, pinned CRC, RAM corruption fail-closed");
  return 0;
}
