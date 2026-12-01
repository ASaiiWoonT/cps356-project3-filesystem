#ifndef PROJECT3_RECYCLE_H
#define PROJECT3_RECYCLE_H

#include "disk.h"
#include <stdint.h>

// Recycle Bin operations
// Hide a file or empty directory and keep it available for restore.
void bin_rm(struct Disk *disk,
            uint32_t current_id,
            const char *name);

// Show the recycled items and where they came from.
void bin_list(const struct Disk *disk);

// Use the original parent if destination is NULL, or the supplied directory otherwise.
void bin_restore(struct Disk *disk,
                 uint32_t current_id,
                 const char *name,
                 const char *destination);

// Permanently free the matching recycled item.
void bin_delete(struct Disk *disk,
                const char *name);

// Free all recycled slots.
void bin_empty(struct Disk *disk);

#endif // PROJECT3_RECYCLE_H