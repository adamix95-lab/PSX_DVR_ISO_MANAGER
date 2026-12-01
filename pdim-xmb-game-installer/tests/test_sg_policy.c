#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "sg_policy.h"
int main(void){
  char p[32],q[32];
  assert(sg_iso_filename_allowed("ICO.iso"));
  assert(sg_iso_filename_allowed("Killzone.ISO"));
  assert(sg_target_partition("ICO.iso","SCES_507.60",p,sizeof(p)));
  assert(!strcmp(p,"PP.SCES50760"));
  assert(sg_target_partition("Killzone.ISO","SCUS_974.02",p,sizeof(p)));
  assert(!strcmp(p,"PP.SCUS97402"));
  assert(sg_target_matches_identity("Killzone.ISO","SCUS_974.02","PP.SCUS97402"));
  assert(!sg_target_matches_identity("Killzone.ISO","SCUS_974.02","PP.KILLZONE-SCUS97402"));
  assert(!sg_target_matches_identity("Killzone.ISO","SCUS_974.02","PP.DVRISO"));
  assert(!sg_target_matches_identity("Killzone.ISO","SCUS_974.02","PP.SLUS20144"));
  assert(!sg_target_matches_identity("Killzone.ISO","SCUS_974.02",NULL));
  assert(sg_target_partition("MGS2.iso","SLUS_201.44",p,sizeof(p)));
  assert(!strcmp(p,"PP.SLUS20144"));
  assert(sg_target_partition("Metal Slug Anthology.iso","SLUS_214.50",p,sizeof(p)));
  assert(!strcmp(p,"PP.SLUS21450"));
  /* Different legal ISO filenames with the same Game ID share one target.
   * The scanner must reject the duplicate, rather than overwriting either. */
  assert(sg_target_partition("KILLZONE.iso","SCUS_974.02",p,sizeof(p)));
  assert(sg_target_partition("different title.iso","SCUS_974.02",q,sizeof(q)));
  assert(!strcmp(p,q));
  /* 0x10000000 sectors == 137,438,953,472 bytes. The entire
   * 128 MiB partition must fit; equality with the limit is valid. */
  assert(sg_lba28_target_ok(0x0FFC0000u,0x00040000u));
  assert(!sg_lba28_target_ok(0x0FFC0001u,0x00040000u));
  assert(!sg_lba28_target_ok(0x10000000u,0x00040000u));
  assert(!sg_lba28_target_ok(0,0x00040000u));
  assert(!sg_lba28_target_ok(0x00100000u,0));
  assert(!sg_lba28_target_ok(0x00100000u,0x00020000u));
  assert(sg_legacy_partition_for_id("PP.KILLZONE-SCUS97402","SCUS_974.02"));
  assert(sg_legacy_partition_for_id("PP.ICO-SCES50760","SCES_507.60"));
  assert(!sg_legacy_partition_for_id("PP.KILLZONE-SCUS97402","SLUS_201.44"));
  assert(!sg_legacy_partition_for_id("PP.SCUS97402","SCUS_974.02"));
  assert(!sg_legacy_partition_for_id("PP.DVRISO","SCUS_974.02"));
  assert(!sg_legacy_partition_for_id("PP.TOOLONGSTEM0-SCUS97402","SCUS_974.02"));
  assert(!sg_legacy_partition_for_id("PP.NOT-VALID-SCUS97402","SCUS_974.02"));
  assert(!sg_iso_filename_allowed("broken..iso"));
  assert(!sg_iso_filename_allowed("malicious=name.iso"));
  assert(!sg_iso_filename_allowed("dir/game.iso"));
  assert(!sg_iso_filename_allowed("game\\data.iso"));
  assert(!sg_iso_filename_allowed("bad\nname.iso"));
  assert(!sg_iso_filename_allowed("game.jpg"));
  assert(!sg_iso_filename_allowed("bad.iso/"));
  assert(!sg_iso_filename_allowed("game\303\263.iso"));
  char big[102];memset(big,'x',96);memcpy(big+96,".iso",5);
  assert(!sg_iso_filename_allowed(big));
  assert(!sg_target_partition("ICO.iso","NOT_AN_ID",p,sizeof(p)));
  assert(!sg_target_partition("ICO.iso","SCES_507.60",p,12));
  assert(!p[0]);
  assert(!sg_target_partition("bad.iso/","SCES_507.60",p,sizeof(p)));
  puts("PASS: ID-only APA names, legacy guard policy, FIX95 filenames, bounds.");
  return 0;
}
