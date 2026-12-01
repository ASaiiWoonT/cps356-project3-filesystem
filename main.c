
#include "disk.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>


// The command loop is defined in shell.c. This declaration lets main call it.
void shell_run(struct Disk *disk, const char *disk_path);


// Build a small study image with one directory and one file in the Recycle Bin.
static int create_example(struct Disk *disk)
{
    // Start with the root directory and reserve two more slots.
    disk_init(disk);
    struct Item *school = disk_allocate(disk);
    struct Item *notes = disk_allocate(disk);
    if (school == NULL || notes == NULL) {
        return 0;
    }

    // Add /school as a directory under the root.
    school->type = DIRECTORY_ITEM;
    school->parent_id = ROOT_ID;
    strcpy(school->name, "school");

    // Put notes.txt in the bin and keep its original parent and contents.
    notes->parent_id = school->id;
    strcpy(notes->name, "notes.txt");
    memcpy(notes->content, "hello", 5);
    notes->size = 5;                // The file holds five bytes, with no terminator.
    notes->state = RECYCLED;
    strcpy(notes->original_path, "/school");
    notes->deleted_at = 1;          // Fixed timestamp for the demo.
    return 1;
}

// Open the interactive shell by default. The seed and show commands are for the study demo.
int main(int argc, char **argv)
{
    // Use the default disk image unless a path was given on the command line.
    if (argc == 1 || argc == 2) {
        const char *disk_path = "virtual_disk.bin";

        if (argc == 2) {
            disk_path = argv[1];
        }

        // Try to load the image before starting the shell.
        struct Disk shell_disk;
        enum DiskResult result = disk_load(&shell_disk, disk_path);

        // A missing image gets a fresh disk. A damaged or unreadable image stops startup.
        if (result == DISK_MISSING) {
            disk_init(&shell_disk);
            printf("New virtual disk initialized.\n");
        }
        else if (result == DISK_OK) {
            printf("Virtual disk loaded successfully.\n");
        }
        else {
            fprintf(stderr, "Error: Could not load virtual disk.\n");
            return 1;
        }

        printf("Welcome to OS Shell Simulator!\n");

        // Pass the loaded disk and its save path to the command loop.
        shell_run(&shell_disk, disk_path);

        return 0;
    }

    // The study demo expects seed or show followed by an image path.
    if (argc != 3 || (strcmp(argv[1], "seed") != 0 && strcmp(argv[1], "show") != 0)) {
        fprintf(stderr, "Usage: %s seed|show image-path\n", argv[0]);
        return 1;
    }

    struct Disk disk;
    enum DiskResult loaded = disk_load(&disk, argv[2]);
    // Seed saves a sample image only at a new path.
    if (strcmp(argv[1], "seed") == 0) {
        if (loaded != DISK_MISSING) {
            fprintf(stderr, "Choose a new path for the demonstration image.\n");
            return 1;
        }
        if (!create_example(&disk) || disk_save(&disk, argv[2]) != DISK_OK) {
            fprintf(stderr, "Could not save the demonstration image.\n");
            return 1;
        }
        puts("Saved the example.");
        return 0;
    }

    // Show needs an existing valid image.
    if (loaded != DISK_OK) {
        fprintf(stderr, "Could not load %s (result %d).\n", argv[2], loaded);
        return 1;
    }

    // Print each used slot, including any recycled file and its original location.
    for (int i = 0; i < MAX_ITEMS; ++i) {
        const struct Item *item = &disk.items[i];
        if (item->state == FREE) {
            continue;
        }
        printf("ID %" PRIu32 ", parent %" PRIu32 ": %s",
               item->id, item->parent_id, item->name);
        if (item->state == RECYCLED) {
            printf(" [recycled from %s]", item->original_path);
        }
        if (item->type == FILE_ITEM) {
            fputs(" = ", stdout);
            fwrite(item->content, 1, item->size, stdout);  // Use the stored byte count.
        }
        putchar('\n');
    }

    printf("Free slots: %d\n", disk_free_slots(&disk));
    return 0;
}
