/* 0.5A USB-first accessory paths; never contains a destination APA/PFS path. */
#ifndef SG_USB_ASSETS_H
#define SG_USB_ASSETS_H
#include <stddef.h>

enum sg_usb_file_kind {
    SG_USB_METADATA=0,
    SG_USB_COVER,
    SG_USB_INDEX,
    SG_USB_BACKUP,
    SG_USB_SCAN_LOG
};
/* root 0: mass0:/PDIM_XMB, root 1: mass0:/DESR_DVR (USB PDIM 1.2).
 * Returns 1 on a valid bounded path, 0 on invalid id/kind/root/capacity.
 * ID is required for METADATA/COVER and must be XXXX_###.##.
 * Index and log paths never accept external filenames.
 */
int sg_usb_asset_path(unsigned root,enum sg_usb_file_kind kind,
                      const char *game_id,char *out,size_t cap);
#endif
