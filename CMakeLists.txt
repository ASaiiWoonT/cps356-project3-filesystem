cmake_minimum_required(VERSION 3.16)
project(Project3 C)

# Use standard C11 for every source file.
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Build the simulator and its disk, file system, and Recycle Bin modules.
add_executable(Project3 main.c disk.c
        shell.c
        fs.c
        fs.h
        recycle.c
        recycle.h)
