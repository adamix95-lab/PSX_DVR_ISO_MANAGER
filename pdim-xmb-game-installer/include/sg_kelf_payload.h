#ifndef SG_KELF_PAYLOAD_H
#define SG_KELF_PAYLOAD_H
#include <stdint.h>

/* Original release 1.2 KELF: SHA256
 * b335a5010adc94635caf735b33229ce377f146f9c256974cc7fd2ebf38684b49
 * Compression is merely an in-ELF storage format, NOT KELF resigning. */
#define SG_KELF_OFFICIAL_SIZE 2026464u
#define SG_KELF_OFFICIAL_CRC  0x60A08352u
#define SG_KELF_SOURCE_MAX    512000u

/* Filled only AFTER driver/pad initialization, never as initial .data. */
extern unsigned char execute_kelf[SG_KELF_OFFICIAL_SIZE];
extern unsigned int size_execute_kelf;

/* 0 = success; -1 = compressed source check, -2 = decompression or CRC. */
int sg_kelf_prepare(void);
/* 0 = verified official source + RAM, -1 = unavailable or changed. */
int sg_kelf_check(void);
int sg_kelf_is_prepared(void);
uint32_t sg_kelf_compressed_crc(void);
uint32_t sg_kelf_compressed_expected_crc(void);
unsigned sg_kelf_compressed_size(void);

#endif
