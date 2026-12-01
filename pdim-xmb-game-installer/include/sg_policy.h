#ifndef SG_POLICY_H
#define SG_POLICY_H
#include <stddef.h>
#include <stdint.h>
/* Pure host-testable policy. Reject ISO names not accepted by FIX95.
 * The existing 1.2 Manager's scanning rules are broader, intentionally:
 * this XMB installer must never create an entry Neutrino will reject. */
int sg_iso_filename_allowed(const char *filename);
/* New targets use PP.<9-char-SERIAL> (e.g. PP.SCUS97402). */
int sg_target_partition(const char *filename,const char *game_id,
                        char *partition,size_t capacity);
/* Validate a full fixed-size partition against the LBA28 ceiling. */
int sg_lba28_target_ok(uint32_t start,uint32_t sectors);
/* Exact ISO/Game ID/PP.<SERIAL> binding, required before APA/PFS/PPAA. */
int sg_target_matches_identity(const char *filename,const char *game_id,
                               const char *partition);
/* Read-only check for old PP.<TITLE>-<SERIAL> names (no migration). */
int sg_legacy_partition_for_id(const char *partition,const char *game_id);
#endif
