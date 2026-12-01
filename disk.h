#ifndef DISK_H
#define DISK_H

#include <stdint.h>

#define MAX_ITEMS 32     // Root and recycled items also use slots.
#define MAX_CONTENT 512  // Maximum bytes in one file.
#define ROOT_ID 1u       // Stable ID of the root directory.

enum ItemState { FREE = 0, ACTIVE, RECYCLED };  // A zeroed slot is free.
// Both files and directories use the same kind of slot.
enum ItemType { FILE_ITEM, DIRECTORY_ITEM };

// Shared buffer size for paths, including the ending null byte.
#define MAX_PATH_LENGTH 1024

// One record holds the item's name, location, state, and contents if it is a file.
struct Item {
    uint32_t id;                   // IDs are never reused, even when slots are.
    uint32_t parent_id;            // Parent ID, or 0 for the root.
    char name[32];
    enum ItemType type;
    enum ItemState state;
    uint32_t size;                 // Count the content bytes only.
    // File bytes are stored inside the record. Use size to know how many bytes are valid.
    char content[MAX_CONTENT];
    char original_path[MAX_PATH_LENGTH];       // Parent path when the item was removed.
    int64_t deleted_at;            // Time the item was moved to the bin.
};

// This is the whole virtual disk kept in memory and written to the image.
struct Disk {
    uint32_t next_id;  // Save the next ID so numbering continues after restart.
    struct Item items[MAX_ITEMS];
};

// Distinguish a missing image from a file error or an invalid image.
enum DiskResult { DISK_OK, DISK_MISSING, DISK_IO_ERROR, DISK_BAD_IMAGE };

// Set up a fresh disk and its root directory.
void disk_init(struct Disk *disk);
// Count entries available for allocation.
int disk_free_slots(const struct Disk *disk);
// Find an active or recycled item by ID.
struct Item *disk_find(struct Disk *disk, uint32_t id);
// Validate the command before reserving a slot.
// Returns NULL when no slot or ID is available.
struct Item *disk_allocate(struct Disk *disk);
// Free a recycled entry and return whether it was released.
int disk_release(struct Disk *disk, uint32_t id);
// Write the disk state to the given image path.
enum DiskResult disk_save(const struct Disk *disk, const char *path);
// Load a valid image from the given path.
enum DiskResult disk_load(struct Disk *disk, const char *path);

#endif
