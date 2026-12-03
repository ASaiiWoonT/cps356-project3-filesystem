#ifndef PROJECT3_FS_H
#define PROJECT3_FS_H

#include "disk.h"
#include <stddef.h>

// Shared file system helper functions
// Look up a visible child by name within one directory.
struct Item *fs_find_child(struct Disk *disk,
                           uint32_t parent_id,
                           const char *name);

// Look up an item by absolute or relative path.
struct Item *fs_resolve_path(struct Disk *disk,
                             uint32_t current_id,
                             const char *path);

// Write the absolute path into the caller's buffer.
int fs_get_path(struct Disk *disk,
                uint32_t current_id,
                char *path,
                size_t path_size);

// Check whether a directory has any visible children.
int fs_has_children(struct Disk *disk,
                    uint32_t directory_id);

// Directory operations
// Create an empty directory in the current directory.
void fs_mkdir(struct Disk *disk,
              uint32_t current_id,
              const char *name);

// Update the current directory ID only if the destination is a directory.
void fs_cd(struct Disk *disk,
           uint32_t *current_id,
           const char *path);

// Print the current directory's absolute path.
void fs_pwd(struct Disk *disk,
            uint32_t current_id);

// Print the visible files and directories in the current directory.
void fs_ls(struct Disk *disk,
           uint32_t current_id);

// File operations
// Create an empty file in the current directory.
void fs_touch(struct Disk *disk,
              uint32_t current_id,
              const char *name);

// Replace an existing file's contents with the supplied text.
void fs_write(struct Disk *disk,
              uint32_t current_id,
              const char *path,
              const char *content);

// Print the bytes stored in a file.
void fs_read(struct Disk *disk,
             uint32_t current_id,
             const char *path);
// Copy and move operations
// Make an independent copy of a file at the destination.
void fs_cp(struct Disk *disk,
           uint32_t current_id,
           const char *source,
           const char *destination);

// Move or rename an item while keeping the same ID.
void fs_mv(struct Disk *disk,
           uint32_t current_id,
           const char *source,
           const char *destination);

// Report whether files with this exact name are active, recycled, or absent.
void fs_find(struct Disk *disk,
             const char *name);


#endif // PROJECT3_FS_H
