#include "sg_usb_assets.h"
#include <stdio.h>
#include <string.h>

static int valid_id(const char *id) {
    if(!id || strlen(id)!=11)return 0;
    for(int i=0;i<4;i++)if(id[i]<'A'||id[i]>'Z')return 0;
    if(id[4]!='_' || id[8]!='.')return 0;
    for(int i=5;i<11;i++)
        if(i!=8 && (id[i]<'0'||id[i]>'9'))return 0;
    return 1;
}
int sg_usb_asset_path(unsigned root,enum sg_usb_file_kind kind,
                      const char *game_id,char *out,size_t cap) {
    static const char * const roots[]={"mass0:/PDIM_XMB","mass0:/DESR_DVR"};
    const char *folder=NULL,*name=NULL,*extension=NULL;
    char file[32];
    int n;
    if(!out || !cap)return 0;
    out[0]=0;
    if(root>=sizeof(roots)/sizeof(roots[0]))return 0;
    switch(kind) {
        case SG_USB_METADATA:
            if(!valid_id(game_id))return 0;
            folder="GAME_DATA";extension=".TXT";name=game_id;
            break;
        case SG_USB_COVER:
            if(!valid_id(game_id))return 0;
            folder="ART";
            n=snprintf(file,sizeof(file),"%s_COV.png",game_id);
            if(n<=0||(size_t)n>=sizeof(file))return 0;
            name=file;extension="";
            break;
        case SG_USB_INDEX:
            folder=NULL;name="COVERS.IDX";extension="";break;
        case SG_USB_BACKUP:
            folder=NULL;name="COVERS.BAK";extension="";break;
        case SG_USB_SCAN_LOG:
            folder=NULL;name="COVER_SCAN.LOG";extension="";break;
        default: return 0;
    }
    n=folder?snprintf(out,cap,"%s/%s/%s%s",roots[root],folder,name,extension):
             snprintf(out,cap,"%s/%s",roots[root],name);
    if(n<=0||(size_t)n>=cap){out[0]=0;return 0;}
    return 1;
}
