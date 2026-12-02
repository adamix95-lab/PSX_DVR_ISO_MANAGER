#include "sg_metadata.h"
#include <ctype.h>
#include <string.h>

/* Must not rely on untrusted metadata to infer the target Game ID. */
static int valid_id(const char *s) {
    if(!s || strlen(s)!=11)return 0;
    for(int i=0;i<4;i++)if(s[i]<'A'||s[i]>'Z')return 0;
    if(s[4]!='_' || s[8]!='.')return 0;
    for(int i=5;i<11;i++) {
        if(i==8)continue;
        if(s[i]<'0'||s[i]>'9')return 0;
    }
    return 1;
}
static int read_field(const char **at,const char *end,const char *key,
                      char *out,size_t cap) {
    const char *p=*at;
    size_t k=strlen(key);
    if((size_t)(end-p)<k+2 || memcmp(p,key,k) || p[k]!='=')return 0;
    p+=k+1;
    const char *newline=memchr(p,'\n',(size_t)(end-p));
    if(!newline)return 0;
    size_t length=(size_t)(newline-p);
    if(length==0 || length>=cap)return 0;
    for(size_t i=0;i<length;i++){
        unsigned char c=(unsigned char)p[i];
        /* Untrusted HTML must never reach XMB metadata unescaped. */
        if(c<0x20 || c>0x7e || c=='=' || c=='<' || c=='>')return 0;
    }
    memcpy(out,p,length);
    out[length]=0;
    *at=newline+1;
    return 1;
}
static int valid_date(const char *s) {
    if(strlen(s)!=10 || s[4]!='-' || s[7]!='-')return 0;
    for(int i=0;i<10;i++)
        if(i!=4&&i!=7 && (s[i]<'0'||s[i]>'9'))return 0;
    if(!strcmp(s,"0000-00-00"))return 1;
    int month=(s[5]-'0')*10+s[6]-'0';
    int day=(s[8]-'0')*10+s[9]-'0';
    return month>=1&&month<=12&&day>=1&&day<=31;
}
static int valid_region(const char *s) {
    for(const char *p=s;*p;p++)
        if(!(*p>='A'&&*p<='Z') && !(*p>='0'&&*p<='9') &&
           *p!='-')return 0;
    return 1;
}
int sg_meta_parse(const char *data,size_t bytes,const char *expected_id,
                  sg_game_metadata *out) {
    const char prefix[]="PDIM_META_V1\n";
    const char suffix[]="SOURCE=PSXDatacenter\nEND\n";
    sg_game_metadata tmp;
    if(!out)return 0;
    memset(out,0,sizeof(*out));
    if(!data || !valid_id(expected_id) || bytes>SG_META_MAX_BYTES ||
       bytes<sizeof(prefix)-1+sizeof(suffix)-1+30 ||
       memchr(data,0,bytes) || memcmp(data,prefix,sizeof(prefix)-1))
        return 0;
    memset(&tmp,0,sizeof(tmp));
    const char *at=data+sizeof(prefix)-1;
    const char *end=data+bytes;
    if(!read_field(&at,end,"ID",tmp.id,sizeof(tmp.id)) ||
       strcmp(tmp.id,expected_id) ||
       !read_field(&at,end,"TITLE",tmp.title,sizeof(tmp.title)) ||
       !read_field(&at,end,"PUBLISHER",tmp.publisher,sizeof(tmp.publisher)) ||
       !read_field(&at,end,"DEVELOPER",tmp.developer,sizeof(tmp.developer)) ||
       !read_field(&at,end,"GENRE",tmp.genre,sizeof(tmp.genre)) ||
       !read_field(&at,end,"DATE",tmp.date,sizeof(tmp.date)) ||
       !read_field(&at,end,"REGION",tmp.region,sizeof(tmp.region)) ||
       !valid_date(tmp.date) || !valid_region(tmp.region))
        return 0;
    if((size_t)(end-at)!=sizeof(suffix)-1 ||
       memcmp(at,suffix,sizeof(suffix)-1))
        return 0;
    *out=tmp;
    return 1;
}
