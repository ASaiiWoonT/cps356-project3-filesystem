#ifndef PROJECT3_RECYCLE_H
#define PROJECT3_RECYCLE_H

#include "disk.h"
#include <stdint.h>

// Recycle Bin operations
void bin_rm(struct Disk *disk,
            uint32_t current_id,
            const char *name);

void bin_list(const struct Disk *disk);

void bin_restore(struct Disk *disk,
                 uint32_t current_id,
                 const char *name,
                 const char *destination);

void bin_delete(struct Disk *disk,
                const char *name);

void bin_empty(struct Disk *disk);

#endif // PROJECT3_RECYCLE_H