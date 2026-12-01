#include "sg_policy.h"
#include "sg_installer.h"
#include "cover_index.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

/* FIX95's exact -dvd argument validator imposes a 95-byte filename
 * limit and rejects non-ASCII, equals, parent traversal, /, : and backslash.
 * Enforce it BEFORE any new APA/PFS is created. */
int sg_iso_filename_allowed(const char *filename) {
    size_t n;
    if (!filename || !(n=strlen(filename)) || n>95 || n<=4 ||
        filename[0]=='.' || strstr(filename,".."))return 0;
    if(filename[n-4]!='.' ||
       (filename[n-3]!='i' && filename[n-3]!='I') ||
       (filename[n-2]!='s' && filename[n-2]!='S') ||
       (filename[n-1]!='o' && filename[n-1]!='O'))return 0;
    for(size_t i=0;i<n;i++){
        unsigned char c=(unsigned char)filename[i];
        if(c<0x20 || c>0x7e || c=='=' || c==':' || c=='/' || c=='\\')return 0;
    }
    return 1;
}
/* A short, stable new APA target: SCUS_974.02 => PP.SCUS97402.
 * The ISO filename is still checked because FIX95 launches that filename,
 * but it is NEVER part of a newly allocated partition name. */
static int sg_serial_suffix(const char *game_id,char suffix[10]) {
    int k=0;
    if(!desr_valid_game_id(game_id))return 0;
    for(const char *p=game_id;*p;p++) {
        if((*p>='A'&&*p<='Z')||(*p>='0'&&*p<='9')) {
            if(k>=9)return 0;
            suffix[k++]=*p;
        }
    }
    suffix[k]=0;
    return k==9;
}
int sg_target_partition(const char *filename,const char *game_id,
                        char *partition,size_t cap) {
    char suffix[10]={0};
    int n;
    if(!partition || cap==0)return 0;
    partition[0]=0;
    if(!sg_iso_filename_allowed(filename) ||
       !sg_serial_suffix(game_id,suffix))return 0;
    n=snprintf(partition,cap,"PP.%s",suffix);
    if(n<=0 || (size_t)n>=cap || n>=32) {
        partition[0]=0;
        return 0;
    }
    return 1;
}
/* Only a complete 128 MiB PFS target fully inside LBA28 can be used.
 * This is the boundary hardware-tested on the user's DESR-7000. */
int sg_lba28_target_ok(uint32_t start,uint32_t sectors) {
    return start!=0 && sectors==SG_SECTORS &&
           (uint64_t)start+sectors<=SG_LBA28_LIMIT &&
           start<=0x0FFFFFFFu-11u;
}
/* Fail-closed: a generated target must match the selected ISO and serial.
 * Use before probing an APA target and before any PFS/PPAA write. */
int sg_target_matches_identity(const char *filename,const char *game_id,
                               const char *partition) {
    char expected[32];
    return partition &&
           sg_target_partition(filename,game_id,expected,sizeof(expected)) &&
           !strcmp(expected,partition);
}
/* Old v0.1-v0.4 targets used PP.<TITLE-UP-TO-10>-<SERIAL>.
 * Recognize them read-only by serial to prevent creating a second shortcut
 * for the same Game ID after switching to PP.<SERIAL>.
 * No legacy partition is renamed, mounted for writing or deleted. */
int sg_legacy_partition_for_id(const char *name,const char *game_id) {
    char suffix[10]={0};
    if(!name || strncmp(name,"PP.",3) ||
       !sg_serial_suffix(game_id,suffix))return 0;
    const char *stem=name+3;
    const char *dash=strrchr(stem,'-');
    if(!dash || strcmp(dash+1,suffix))return 0;
    size_t n=(size_t)(dash-stem);
    if(n==0||n>10)return 0;
    for(size_t i=0;i<n;i++)
        if(!((stem[i]>='A'&&stem[i]<='Z')||
             (stem[i]>='0'&&stem[i]<='9')))return 0;
    return 1;
}
