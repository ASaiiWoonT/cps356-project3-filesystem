CPS 356 Operating Systems
Project 3: Command Line Shell Simulator
Team 9

Requirements
------------
Use Ubuntu or another Linux system with CMake 3.16 or newer and a
C11 compiler such as GCC.

Build
-----
Extract the submission ZIP. From the extracted submission folder, run:

    cd Code
    cmake -S . -B build
    cmake --build build

Run
---
From Code/, start the simulator with:

    ./build/Project3

The default disk image is virtual_disk.bin in the working directory.
To choose a different image, pass its path:

    ./build/Project3 ta-demo.bin

The program loads an existing image or starts a new disk if the image
is missing. Use the same path to reopen a disk. Enter exit at the
os_shell prompt to save your changes and close the simulator.

Quick test
----------
Start with an unused image path such as ta-demo.bin. At the os_shell
prompt, enter:

    mkdir demo
    cd demo
    touch "test file.txt"
    write "test file.txt" "hello after restart"
    rm "test file.txt"
    ls
    bin
    exit

The directory listing is empty after rm. The Recycle Bin lists the file
with /demo as its original location. Reopen the same image from Code/:

    ./build/Project3 ta-demo.bin

At the os_shell prompt, enter:

    bin
    restore "test file.txt"
    cd demo
    read "test file.txt"
    bin
    exit

The restored file prints "hello after restart". The final bin listing
is empty.

Command reference
-----------------
    pwd                      Show the current directory path
    ls                       List files and directories
    cd PATH                  Change the current directory
    mkdir NAME               Create a directory
    touch NAME               Create an empty file
    write FILE "TEXT"        Replace a file's contents
    read FILE                Display a file's contents
    cp SOURCE DESTINATION    Copy a file
    mv SOURCE DESTINATION    Move or rename a file or directory
    rm NAME                  Recycle a file or an empty directory
    bin                      List recycled items
    restore NAME [PATH]      Restore to the original or specified directory
    delete NAME              Permanently delete a recycled item
    emptybin                 Permanently delete all recycled items
    exit                     Save the disk image and exit

Paths may be absolute or relative. Use double quotes around names or
paths containing spaces. The disk holds 32 items, including the root
and recycled items. Each file holds up to 512 bytes. A recycled item
keeps its slot until it is permanently deleted.


Add two shell commands:

| Command | What it does |
|---|---|
| `append SOURCE DESTINATION` | Adds the source file’s bytes to the end of an existing destination file. The source stays intact when the paths refer to different files. |
| `find NAME [START_DIR]` | Prints the full path of every active file with that exact name. It searches from `/` by default. Pass `.` to search the current folder and its subfolders. |

I tested these snippets in a temporary copy with compiler warnings treated as errors. Your project files are untouched.

## 1. Add the declarations to `fs.h`

In fs.h[fs.h](sandbox:/home/sai-woon-tip/Documents/Projects/CPS356/Project3/fs.h), paste these just above `#endif // PROJECT3_FS_H`:

```c
void fs_append(struct Disk *disk, uint32_t current_id,
               const char *source, const char *destination);

void fs_find_files(struct Disk *disk, uint32_t current_id,
                   const char *name, const char *start_path);
```

## 2. Add the functions to `fs.c`

In fs.c:352[fs.c](sandbox:/home/sai-woon-tip/Documents/Projects/CPS356/Project3/fs.c:352), paste this **after `fs_read()` ends and before `resolve_destination()`**. The file already includes `<string.h>` for `memmove()` and `strcmp()`.

```c
void fs_append(struct Disk *disk, uint32_t current_id,
               const char *source, const char *destination)
{
    struct Item *src = fs_resolve_path(disk, current_id, source);
    struct Item *dst = fs_resolve_path(disk, current_id, destination);

    if (src == NULL || dst == NULL ||
        src->type != FILE_ITEM || dst->type != FILE_ITEM) {
        puts("Error: Source and destination must be existing files.");
        return;
    }

    size_t total_size = (size_t)dst->size + src->size;
    if (total_size > sizeof dst->content) {
        puts("Error: Combined contents exceed the file size limit.");
        return;
    }

    // File contents are counted bytes, so copy using size.
    memmove(dst->content + dst->size, src->content, src->size);
    dst->size = (uint32_t)total_size;
    puts("File contents appended successfully.");
}

static int find_named_files(struct Disk *disk, uint32_t directory_id,
                            const char *name)
{
    int matches = 0;

    for (int i = 0; i < MAX_ITEMS; i++) {
        struct Item *item = &disk->items[i];

        if (item->state != ACTIVE || item->parent_id != directory_id) {
            continue;
        }

        if (item->type == DIRECTORY_ITEM) {
            matches += find_named_files(disk, item->id, name);
        } else if (item->type == FILE_ITEM && strcmp(item->name, name) == 0) {
            char path[MAX_PATH_LENGTH];

            if (fs_get_path(disk, item->id, path, sizeof path)) {
                puts(path);
                matches++;
            }
        }
    }

    return matches;
}

void fs_find_files(struct Disk *disk, uint32_t current_id,
                   const char *name, const char *start_path)
{
    if (!valid_name(name)) {
        puts("Error: Invalid file name.");
        return;
    }

    struct Item *start = fs_resolve_path(disk, current_id, start_path);
    if (start == NULL || start->type != DIRECTORY_ITEM) {
        puts("Error: Search directory not found.");
        return;
    }

    if (find_named_files(disk, start->id, name) == 0) {
        puts("No matching files found.");
    }
}
```

`append` checks the **512-byte limit before writing**, so a failed append preserves the destination. It joins the bytes directly, so include a space in one file if you want a space between the two pieces of text. `find` follows active directories and skips recycled items.

## 3. Connect the commands in `shell.c`

In shell.c:281[shell.c](sandbox:/home/sai-woon-tip/Documents/Projects/CPS356/Project3/shell.c:281), insert these branches **after the `mv` branch and before the `exit` branch**:

```c
        else if (strcmp(args[0], "append") == 0) {
            if (argc != 3) {
                puts("Usage: append SOURCE DESTINATION");
                continue;
            }

            fs_append(disk, current_id, args[1], args[2]);
        }

        else if (strcmp(args[0], "find") == 0) {
            if (argc != 2 && argc != 3) {
                puts("Usage: find NAME [START_DIR]");
                continue;
            }

            const char *start_path = argc == 3 ? args[2] : "/";
            fs_find_files(disk, current_id, args[1], start_path);
        }
```

## 4. Try both commands

In a fresh virtual disk, enter:

```text
mkdir work
cd work
touch first.txt
write first.txt "Hello "
touch second.txt
write second.txt "world!"
append second.txt first.txt
read first.txt
find first.txt
find first.txt .
```

`read first.txt` prints `Hello world!`. Both searches print `/work/first.txt`. If you want to **keep both originals and combine them into a third file**, start with `cp first.txt combined.txt` before appending, then run `append second.txt combin



    static int find_named_files(struct Disk *disk, uint32_t directory_id,
                            const char *name)

        int matches = 0;

        for (int i = 0; i < MAX_ITEMS; i++) {
            struct Item *item = &disk->items[i];

            if (item->state != ACTIVE || item->parent_id != directory_id) {
                continue;
            }

            if (item->type == DIRECTORY_ITEM) {
                matches += find_named_files(disk, item->id, name);
            } else if (item->type == FILE_ITEM && strcmp(item->name, name) == 0) {
                char path[MAX_PATH_LENGTH];

                if (fs_get_path(disk, item->id, path, sizeof path)) {
                    puts(path);
                    matches++;
                }
            }
        }

        return matches;
    }

    void fs_find_files(struct Disk *disk, uint32_t current_id,
                       const char *name, const char *start_path)
    {
        if (!valid_name(name)) {
            puts("Error: Invalid file name.");
            return;
        }

        struct Item *start = fs_resolve_path(disk, current_id, start_path);
        if (start == NULL || start->type != DIRECTORY_ITEM) {
            puts("Error: Search directory not found.");
            return;
        }

        if (find_named_files(disk, start->id, name) == 0) {
            puts("No matching files found.");
        }
    }
ed.txt`.