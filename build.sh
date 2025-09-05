#!/bin/sh

gcc -g -I ./generic/include generic/src/bootloader_comm.c generic/src/bootloader.c posix/main.c posix/comm.c posix/can.c posix/flash.c -o main
