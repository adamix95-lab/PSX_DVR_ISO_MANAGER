#ifndef SG_INSTALLER_H
#define SG_INSTALLER_H
#include <stddef.h>
#include <stdint.h>
#define SG_COUNT 128
#define SG_NAME 128
#define SG_PART 32
#define SG_ID 12
#define SG_SOURCE_PART "hdd0:PP.DVRISO"
#define SG_SOURCE_MOUNT "pfs1:"
#define SG_DEST_MOUNT "pfs0:"
#define SG_SECTORS 0x00040000U
#define SG_LBA28_LIMIT 0x10000000ULL
/* Fail-closed Sony PSX1 / DESR-7000 ceiling: classic 40 GB PS2 game area.
 * Larger user-defined layouts need separate raw-layout verification first.
 * This boundary is NOT a guarantee that 128 MiB is actually available. */
#define SG_DESR_PS2_GAME_AREA_LIMIT 0x04A817C8ULL
typedef struct {
  char filename[SG_NAME];
  char game_id[SG_ID];
  char partition[SG_PART];
  int cover_available;
  int id_source; /* index, backup, scan log or live ISO; displayed in UI */
} sg_game;
enum {
  SG_ID_SOURCE_NONE=0,
  SG_ID_SOURCE_INDEX=1,
  SG_ID_SOURCE_BACKUP=2,
  SG_ID_SOURCE_SCAN_LOG=3,
  SG_ID_SOURCE_ISO=4
};
extern sg_game sg_games[SG_COUNT];
extern int sg_count;
int sg_scan(void);
/* Best-effort live ISO Game ID probe.
   1: verified against COVERS.IDX
   0: ISO accessible but Game ID not detectable (trusted-index fallback)
  -1: I/O failure / unreadable image (block writes)
  -2: detected DIFFERENT Game ID (block writes) */
enum {
  SG_ISO_ID_MISMATCH = -2,
  SG_ISO_ID_IO_ERROR = -1,
  SG_ISO_ID_INDEX_ONLY = 0,
  SG_ISO_ID_MATCH = 1,
  SG_ISO_ID_INDEX_READER = 2
};
int sg_check_iso_id(const sg_game *g);
/* 1: ISO ID found, 0: no ID, 2: DVR sector read unsupported,
  -1: image open failed. Never writes. */
int sg_probe_iso_id(const char *filename,char out[SG_ID]);
/* Resolve missing Game ID on demand, not on every file during scan. */
int sg_resolve_selected(sg_game *game);
int sg_png_validate_source(const char *source);
int sg_preflight(const sg_game *g,int lang);
int sg_install_core(const sg_game *g,int lang);
int sg_register_xmb(const sg_game *g,int lang);
int sg_probe(const sg_game *g,uint32_t *start,uint32_t *sectors);
int sg_validate_payload(const sg_game *g,int lang,uint32_t *start,uint32_t *sectors);
/* Print first failing read-only integrity checks after -61, never writes. */
void sg_diagnose_shortcut(const sg_game *g,int lang);
void sg_build_boot(const sg_game *g,int lang,char *out,size_t cap);
void sg_build_execute(const sg_game *g,char *out,size_t cap);
void sg_build_info(const sg_game *g,char *out,size_t cap);
void sg_build_sys(char *out,size_t cap);
void sg_build_icon(const sg_game *g,char *out,size_t cap);
uint32_t sg_crc_bytes(const void *src,int n);
int sg_crc_file(const char *p,uint32_t *sz,uint32_t *hash);
const char *sg_error(int code);
#endif
