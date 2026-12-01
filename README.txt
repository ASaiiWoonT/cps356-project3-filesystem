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