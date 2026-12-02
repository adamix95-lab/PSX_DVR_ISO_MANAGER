/* 0.5A bounded, portable, read-only PS2 metadata cache format.
 * Metadata is advisory and never changes ISO, APA or boot parameters. */
#ifndef SG_METADATA_H
#define SG_METADATA_H
#include <stddef.h>
#include "sg_installer.h"

#define SG_META_MAX_BYTES 768
#define SG_META_TITLE_SIZE 96
#define SG_META_COMPANY_SIZE 64
#define SG_META_GENRE_SIZE 64
#define SG_META_REGION_SIZE 16

typedef struct {
    char id[SG_ID];
    char title[SG_META_TITLE_SIZE];
    char publisher[SG_META_COMPANY_SIZE];
    char developer[SG_META_COMPANY_SIZE];
    char genre[SG_META_GENRE_SIZE];
    char date[11]; /* YYYY-MM-DD or 0000-00-00 */
    char region[SG_META_REGION_SIZE];
} sg_game_metadata;

/* Strict PDIM_META_V1 order. 1=valid and ID matches; 0=reject.
 * No disk or network operations; no writes to the input. */
int sg_meta_parse(const char *data,size_t bytes,const char *expected_id,
                  sg_game_metadata *out);

/* Reads only mass0:/PDIM_XMB/GAME_DATA/<ID>.TXT, with fallback to
 * mass0:/DESR_DVR/GAME_DATA/<ID>.TXT (USB PDIM 1.2 layout).
 * 1=record, 0=not found, -2=invalid, -3=USB read error.
 * No HDD source mount, no APA/PFS writes. */
int sg_meta_read_game(const sg_game *game,sg_game_metadata *out);
#endif
