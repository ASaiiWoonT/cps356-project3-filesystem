#include "recycle.h"
#include "disk.h"
#include "fs.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

// Limit the size of a command line and how many parts it can have.
#define MAX_INPUT 1024
#define MAX_ARGS 10

// Split the input in place. Quoted spaces stay in the same argument.
static int parse_command(char *input, char *args[])
{
    int argc = 0;
    char *p = input;

    while (*p != '\0') {

        // Skip spaces between arguments.
        while (isspace((unsigned char)*p)) {
            p++;
        }

        if (*p == '\0') {
            break;
        }

        // Stop before the argument list runs out of room.
        if (argc >= MAX_ARGS) {
            return -1;
        }

        // Take everything up to the closing quote as one argument.
        if (*p == '"') {
            p++;
            args[argc++] = p;

            while (*p != '\0' && *p != '"') {
                p++;
            }

            if (*p != '"') {
                return -1;
            }

            // End the quoted argument in place so args can point into the input buffer.
            *p = '\0';
            p++;

            // A quoted argument must end the line or be followed by a space.
            if (*p != '\0' &&
                !isspace((unsigned char)*p)) {
                return -1;
            }
        }
        else {
            // An unquoted argument ends at the next space.
            args[argc++] = p;

            while (*p != '\0' &&
                   !isspace((unsigned char)*p)) {

                if (*p == '"') {
                    return -1;
                }

                p++;
            }

            if (*p != '\0') {
                *p = '\0';
                p++;
            }
        }
    }

    return argc;
}

// Read one command at a time. Each session starts at the root.
void shell_run(struct Disk *disk, const char *disk_path)
{
    char input[MAX_INPUT];
    char *args[MAX_ARGS];
    char current_path[MAX_PATH_LENGTH];

    uint32_t current_id = ROOT_ID;

    while (1) {

        // Use the current directory path in the prompt.
        if (fs_get_path(disk, current_id,
                        current_path, sizeof(current_path))) {
            printf("os_shell%s> ", current_path);
        }
        else {
            printf("os_shell?> ");
        }

        // Show the prompt immediately before waiting for input.
        fflush(stdout);

        // End the loop when input runs out. The exit command handles saving.
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }

        // Discard the rest of a long line before reading the next command.
        if (strchr(input, '\n') == NULL && !feof(stdin)) {
            int ch;

            while ((ch = getchar()) != '\n' && ch != EOF) {
            }

            printf("Error: Input is too long.\n");
            continue;
        }

        // Remove the line ending before splitting the input.
        input[strcspn(input, "\r\n")] = '\0';

        int argc = parse_command(input, args);

        // Reject malformed input and skip blank lines before dispatching.
        if (argc < 0) {
            printf("Error: Invalid command format.\n");
            continue;
        }

        if (argc == 0) {
            continue;
        }

        // Each branch checks the argument count before calling its handler.
        if (strcmp(args[0], "mkdir") == 0) {

            if (argc != 2) {
                printf("Usage: mkdir [dirname]\n");
                continue;
            }

            fs_mkdir(disk, current_id, args[1]);
        }

        // Move an item to the bin so it can still be restored.
        else if (strcmp(args[0], "rm") == 0) {

            if (argc != 2) {
                printf("Usage: rm [name]\n");
                continue;
            }

            bin_rm(disk, current_id, args[1]);
        }

        // Show recycled items from all directories.
        else if (strcmp(args[0], "bin") == 0) {

            if (argc != 1) {
                printf("Usage: bin\n");
                continue;
            }

            bin_list(disk);
        }

        // Use the original parent unless the user supplies a destination.
        else if (strcmp(args[0], "restore") == 0) {

            if (argc == 2) {
                bin_restore(disk, current_id, args[1], NULL);
            }
            else if (argc == 3) {
                bin_restore(disk, current_id, args[1], args[2]);
            }
            else {
                printf("Usage: restore [name] [destination]\n");
            }
        }

        // Release one recycled item permanently.
        else if (strcmp(args[0], "delete") == 0) {

            if (argc != 2) {
                printf("Usage: delete [name]\n");
                continue;
            }

            bin_delete(disk, args[1]);
        }

        // Release all recycled items.
        else if (strcmp(args[0], "emptybin") == 0) {

            if (argc != 1) {
                printf("Usage: emptybin\n");
                continue;
            }

            bin_empty(disk);
        }
        
        // Pass the current directory ID by address so cd can update it.
        else if (strcmp(args[0], "cd") == 0) {

            if (argc != 2) {
                printf("Usage: cd [path]\n");
                continue;
            }

            fs_cd(disk, &current_id, args[1]);
        }

        // Show the full path of the current directory.
        else if (strcmp(args[0], "pwd") == 0) {

            if (argc != 1) {
                printf("Usage: pwd\n");
                continue;
            }

            fs_pwd(disk, current_id);
        }

        // Show the active children in the current directory.
        else if (strcmp(args[0], "ls") == 0) {

            if (argc != 1) {
                printf("Usage: ls\n");
                continue;
            }

            fs_ls(disk, current_id);
        }

        // Make a new empty file.
        else if (strcmp(args[0], "touch") == 0) {

            if (argc != 2) {
                printf("Usage: touch [filename]\n");
                continue;
            }

            fs_touch(disk, current_id, args[1]);
        }

        // Pass the target path and its replacement text.
        else if (strcmp(args[0], "write") == 0) {

            if (argc != 3) {
                printf("Usage: write [filename] [content]\n");
                continue;
            }

            fs_write(disk, current_id, args[1], args[2]);
        }

        // Show the contents of the requested file.
        else if (strcmp(args[0], "read") == 0) {

            if (argc != 2) {
                printf("Usage: read [filename]\n");
                continue;
            }

            fs_read(disk, current_id, args[1]);
        }

        // Copy a file to a separate record at the destination.
        else if (strcmp(args[0], "cp") == 0) {

            if (argc != 3) {
                printf("Usage: cp [source] [destination]\n");
                continue;
            }

            fs_cp(disk, current_id, args[1], args[2]);
        }

        // Move or rename an existing item.
        else if (strcmp(args[0], "mv") == 0) {

            if (argc != 3) {
                printf("Usage: mv [source] [destination]\n");
                continue;
            }

            fs_mv(disk, current_id, args[1], args[2]);
        }

        // Search all directories for files with the supplied name.
        else if (strcmp(args[0], "find") == 0) {
            if (argc != 2) {
                printf("Usage: find [name]\n");
                continue;
            }

            fs_find(disk, args[1]);
        }

        // Exit only after a successful save, so the user can retry.
        else if (strcmp(args[0], "exit") == 0) {

            if (argc != 1) {
                printf("Usage: exit\n");
                continue;
            }

            printf("Saving virtual file system ... ");

            if (disk_save(disk, disk_path) == DISK_OK) {
                printf("Done.\n");
                return;
            }

            printf("Failed.\n");
        }

        else {
            // No command matched this name.
            printf("Unknown command: %s\n", args[0]);
        }
    }

}
