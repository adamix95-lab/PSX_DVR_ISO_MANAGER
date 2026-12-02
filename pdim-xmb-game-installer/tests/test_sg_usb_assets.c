#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "sg_usb_assets.h"

int main(void) {
    char p[128];
    assert(sg_usb_asset_path(0,SG_USB_METADATA,"SCUS_974.02",p,sizeof(p)));
    assert(!strcmp(p,"mass0:/PDIM_XMB/GAME_DATA/SCUS_974.02.TXT"));
    assert(sg_usb_asset_path(0,SG_USB_COVER,"SLES_538.86",p,sizeof(p)));
    assert(!strcmp(p,"mass0:/PDIM_XMB/ART/SLES_538.86_COV.png"));
    assert(sg_usb_asset_path(1,SG_USB_COVER,"SLES_538.86",p,sizeof(p)));
    assert(!strcmp(p,"mass0:/DESR_DVR/ART/SLES_538.86_COV.png"));
    assert(sg_usb_asset_path(0,SG_USB_INDEX,NULL,p,sizeof(p)));
    assert(!strcmp(p,"mass0:/PDIM_XMB/COVERS.IDX"));
    assert(sg_usb_asset_path(1,SG_USB_BACKUP,NULL,p,sizeof(p)));
    assert(!strcmp(p,"mass0:/DESR_DVR/COVERS.BAK"));
    assert(sg_usb_asset_path(0,SG_USB_SCAN_LOG,NULL,p,sizeof(p)));
    assert(!strcmp(p,"mass0:/PDIM_XMB/COVER_SCAN.LOG"));
    assert(!sg_usb_asset_path(2,SG_USB_INDEX,NULL,p,sizeof(p)));
    assert(!p[0]);
    assert(!sg_usb_asset_path(0,SG_USB_METADATA,"SCUS_974.02/../../",p,sizeof(p)));
    assert(!p[0]);
    assert(!sg_usb_asset_path(0,SG_USB_COVER,"../etc",p,sizeof(p)));
    assert(!sg_usb_asset_path(0,SG_USB_METADATA,"SCUS_974.02",p,6));
    assert(!p[0]);
    assert(!sg_usb_asset_path(0,(enum sg_usb_file_kind)77,NULL,p,sizeof(p)));
    assert(!sg_usb_asset_path(0,SG_USB_COVER,"SCUS_974.02",NULL,sizeof(p)));
    puts("PASS: fixed USB-only metadata, art and cover index paths; traversal/bounds rejected.");
    return 0;
}
