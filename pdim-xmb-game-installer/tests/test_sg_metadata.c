#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "sg_metadata.h"

static const char good[]=
"PDIM_META_V1\n"
"ID=SCUS_974.02\n"
"TITLE=Killzone\n"
"PUBLISHER=Sony\n"
"DEVELOPER=Guerrilla\n"
"GENRE=First Person Shooter\n"
"DATE=2004-11-02\n"
"REGION=NTSC-U\n"
"SOURCE=PSXDatacenter\nEND\n";

int main(void) {
    sg_game_metadata m;
    assert(sg_meta_parse(good,strlen(good),"SCUS_974.02",&m)==1);
    assert(!strcmp(m.title,"Killzone"));
    assert(!strcmp(m.publisher,"Sony"));
    assert(!strcmp(m.date,"2004-11-02"));
    assert(!sg_meta_parse(good,strlen(good),"SLES_538.86",&m));
    assert(!sg_meta_parse(good,strlen(good),"../x",&m));
    assert(!sg_meta_parse(good,strlen(good)-1,"SCUS_974.02",&m));
    assert(!sg_meta_parse(good,strlen(good)+1,"SCUS_974.02",&m));
    assert(!sg_meta_parse(good,strlen(good),"SCUS_974.02",NULL));
    char edited[2048];
    strcpy(edited,good);
    char *t=strstr(edited,"TITLE=Killzone");
    assert(t);
    memcpy(t+6,"<illzone",8);
    assert(!sg_meta_parse(edited,strlen(edited),"SCUS_974.02",&m));
    strcpy(edited,good);
    t=strstr(edited,"ID=SCUS_974.02");
    assert(t);
    memcpy(t+3,"SLUS_974.02",11);
    assert(!sg_meta_parse(edited,strlen(edited),"SCUS_974.02",&m));
    strcpy(edited,good);
    t=strstr(edited,"DATE=2004-11-02");
    assert(t);
    memcpy(t+5,"2004-99-02",10);
    assert(!sg_meta_parse(edited,strlen(edited),"SCUS_974.02",&m));
    strcpy(edited,good);
    strcat(edited,"TRAILING=evil\n");
    assert(!sg_meta_parse(edited,strlen(edited),"SCUS_974.02",&m));
    memset(edited,'A',sizeof(edited));
    assert(!sg_meta_parse(edited,sizeof(edited),"SCUS_974.02",&m));
    puts("PASS: strict metadata V1, bounded fields, correct Game ID, rejection cases.");
    return 0;
}
