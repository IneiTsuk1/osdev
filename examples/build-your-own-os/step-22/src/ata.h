#pragma once
#include <stdint.h>
#include <stdbool.h>

#define SECTOR_SIZE 512

/* Find the IDE controller and the first hard disk on it. Returns false if none. */
bool ata_init(void);

/* Facts about the disk, from the IDENTIFY command. */
const char *ata_model(void);
uint64_t ata_sector_count(void);

/* Read or write `count` sectors starting at sector `lba`. Returns false on error. */
bool ata_read(uint32_t lba, uint8_t count, void *buffer);
bool ata_write(uint32_t lba, uint8_t count, const void *buffer);
