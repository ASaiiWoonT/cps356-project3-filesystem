#include "recycle.h"
#include "fs.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// Pick the newest recycled item matching name (tie-break by highest id).
static struct Item *find_recycled_item(struct Disk *disk,
                                       const char *name)
{
    struct Item *best = NULL;

    for (int i = 0; i < MAX_ITEMS; i++) {
        struct Item *item = &disk->items[i];

        if (item->state == RECYCLED &&
            strcmp(item->name, name) == 0) {

            if (best == NULL ||
                item->deleted_at > best->deleted_at ||
                (item->deleted_at == best->deleted_at &&
                 item->id > best->id)) {
                best = item;
            }
        }
    }

    return best;
}

// Move a file or empty directory to the Recycle Bin.
void bin_rm(struct Disk *disk,
            uint32_t current_id,
            const char *name)
{
    if (name == NULL || name[0] == '\0' ||
        strchr(name, '/') != NULL ||
        strcmp(name, ".") == 0 ||
        strcmp(name, "..") == 0) {
        printf("Error: Invalid item name.\n");
        return;
    }

    struct Item *target =
        fs_find_child(disk, current_id, name);

    if (target == NULL) {
        printf("Error: File or directory not found.\n");
        return;
    }

    if (target->id == ROOT_ID) {
        printf("Error: Cannot remove the root directory.\n");
        return;
    }

    if (target->type == DIRECTORY_ITEM &&
        fs_has_children(disk, target->id)) {
        printf("Error: Directory is not empty.\n");
        return;
    }

    char orig_path[sizeof(target->original_path)];

    if (!fs_get_path(disk, current_id,
                     orig_path, sizeof(orig_path))) {
        printf("Error: Could not resolve current path.\n");
        return;
    }

    strcpy(target->original_path, orig_path);
    target->deleted_at = (int64_t)time(NULL);
    target->state = RECYCLED;

    printf("\"%s\" has been moved to the Recycle Bin.\n",
           target->name);
}

// Display all items currently stored in the Recycle Bin.
void bin_list(const struct Disk *disk)
{
    const struct Item *items[MAX_ITEMS];
    int count = 0;

    for (int i = 0; i < MAX_ITEMS; i++) {
        if (disk->items[i].state == RECYCLED) {
            items[count++] = &disk->items[i];
        }
    }

    if (count == 0) {
        printf("Recycle Bin is empty.\n");
        return;
    }

    // Sort newest first so index 1 matches restore/delete selection.
    for (int i = 0; i < count - 1; i++) {
        for (int j = i + 1; j < count; j++) {
            if (items[j]->deleted_at > items[i]->deleted_at ||
                (items[j]->deleted_at == items[i]->deleted_at &&
                 items[j]->id > items[i]->id)) {
                const struct Item *tmp = items[i];
                items[i] = items[j];
                items[j] = tmp;
            }
        }
    }

    printf("Recycle Bin:\n");

    for (int i = 0; i < count; i++) {
        const struct Item *item = items[i];
        char time_str[32] = "unknown";
        time_t raw = (time_t)item->deleted_at;
        struct tm *tm_info = localtime(&raw);

        if (tm_info != NULL) {
            strftime(time_str, sizeof(time_str),
                     "%Y-%m-%d %H:%M:%S", tm_info);
        }

        if (item->type == DIRECTORY_ITEM) {
            printf("%d. \"%s\" [Directory] | Original Location: %s | Deleted: %s\n",
                   i + 1,
                   item->name,
                   item->original_path,
                   time_str);
        }
        else {
            printf("%d. \"%s\" | Original Location: %s | Size: %" PRIu32 " bytes | Deleted: %s\n",
                   i + 1,
                   item->name,
                   item->original_path,
                   item->size,
                   time_str);
        }
    }
}

// Restore a recycled item to its original directory or a specified directory.
void bin_restore(struct Disk *disk,
                 uint32_t current_id,
                 const char *name,
                 const char *destination)
{
    if (name == NULL || name[0] == '\0') {
        printf("Error: Invalid item name.\n");
        return;
    }

    struct Item *target =
        find_recycled_item(disk, name);

    if (target == NULL) {
        printf("Error: Item '%s' not found in Recycle Bin.\n",
               name);
        return;
    }

    uint32_t dest_id = 0;

    if (destination == NULL) {
        // Look up original parent by ID so a recreated folder doesn't count.
        struct Item *parent =
            disk_find(disk, target->parent_id);

        if (parent == NULL ||
            parent->state != ACTIVE ||
            parent->type != DIRECTORY_ITEM) {
            printf("Error: Original parent directory '%s' no longer exists.\n",
                   target->original_path);
            return;
        }

        dest_id = parent->id;
    }
    else {
        struct Item *dest_dir =
            fs_resolve_path(disk, current_id, destination);

        if (dest_dir == NULL ||
            dest_dir->state != ACTIVE ||
            dest_dir->type != DIRECTORY_ITEM) {
            printf("Error: Destination directory not found.\n");
            return;
        }

        dest_id = dest_dir->id;
    }

    if (fs_find_child(disk, dest_id, target->name) != NULL) {
        printf("Error: An item named '%s' already exists in the destination.\n",
               target->name);
        return;
    }

    char resolved_path[MAX_PATH_LENGTH];

    if (!fs_get_path(disk, dest_id,
                     resolved_path, sizeof(resolved_path))) {
        strcpy(resolved_path,
               destination ? destination : target->original_path);
    }

    target->parent_id = dest_id;
    target->state = ACTIVE;
    target->deleted_at = 0;
    target->original_path[0] = '\0';

    printf("\"%s\" has been successfully restored to %s.\n",
           target->name,
           resolved_path);
}

// Permanently delete a single item from the Recycle Bin.
void bin_delete(struct Disk *disk,
                const char *name)
{
    if (name == NULL || name[0] == '\0') {
        printf("Error: Invalid item name.\n");
        return;
    }

    struct Item *target =
        find_recycled_item(disk, name);

    if (target == NULL) {
        printf("Error: Item '%s' not found in Recycle Bin.\n",
               name);
        return;
    }

    char saved_name[sizeof(target->name)];
    strcpy(saved_name, target->name);

    if (!disk_release(disk, target->id)) {
        printf("Error: Could not permanently delete '%s'.\n",
               saved_name);
        return;
    }

    printf("\"%s\" has been permanently deleted.\n",
           saved_name);
}

// Permanently delete all items in the Recycle Bin.
void bin_empty(struct Disk *disk)
{
    int removed = 0;

    for (int i = 0; i < MAX_ITEMS; i++) {
        if (disk->items[i].state == RECYCLED) {
            if (disk_release(disk, disk->items[i].id)) {
                removed++;
            }
        }
    }

    if (removed == 0) {
        printf("Recycle Bin is already empty.\n");
    }
    else {
        printf("Recycle Bin emptied (%d item(s) permanently deleted).\n",
               removed);
    }
}