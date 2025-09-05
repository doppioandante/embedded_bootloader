#include <bootloader/bootloader.h>
#include <stdlib.h>
#include <stdio.h>
#include "bootloader/bootloader_comm.h"
#include "comm.h"
#include "bootloader.h"

typedef struct {
    bootloader_state_t bl;
    FILE* fp;
} posix_bootloader_t ;

static void posix_flash_erase(bootloader_state_t* bl_state, size_t address);
size_t posix_flash_write(bootloader_state_t* bl_state, size_t address, const uint8_t* data, size_t len);
size_t posix_flash_read(bootloader_state_t* bl_state, size_t address, uint8_t* buf, size_t len);
uint32_t posix_flash_crc(bootloader_state_t* bl_state, uint32_t address, size_t len);
void  posix_set_timeout(bootloader_state_t* bl_state, uint32_t timeout_ms);
void posix_jump(bootloader_state_t* bl_state, size_t address);

bootloader_state_t* create_posix_bootloader(const char* filename, uint8_t* buffer, size_t buffer_size, uint8_t id) {
    static posix_bootloader_t bl;
    static bool init = false;

    if (!init) {
        bl.fp = fopen(filename, "wb");

        bl.bl._eraseFcn = posix_flash_erase;
        bl.bl._writeDataFcn = posix_flash_write;
        bl.bl._readDataFcn = posix_flash_read;
        bl.bl._verifyCrcFcn = posix_flash_crc;
        bl.bl._setTimeoutFcn = posix_set_timeout;
        bl.bl._jumpFcn = posix_jump;

        bootloader_comm_t* comm = create_posix_can_comm(id);
        if (!comm)
            return NULL;

        bootloader_init(&bl.bl, comm, buffer, buffer_size, false);
        init = true;
    }

    return (bootloader_state_t*) &bl;
}

void posix_flash_erase(bootloader_state_t* bl_state, size_t address) {
    posix_bootloader_t* bl = (posix_bootloader_t*) bl_state;
    fseek(bl->fp, SEEK_SET, 0);
}

size_t posix_flash_write(bootloader_state_t* bl_state, size_t address, const uint8_t* data, size_t len) {
    posix_bootloader_t* bl = (posix_bootloader_t*) bl_state;

    (void) address;
    size_t written = fwrite(data, sizeof(uint8_t), len, bl->fp);
    fflush(bl->fp);
    return written;
}

size_t posix_flash_read(bootloader_state_t* bl_state, size_t address, uint8_t* buf, size_t len) {
    posix_bootloader_t* bl = (posix_bootloader_t*) bl_state;

    (void) address;
    fseek(bl->fp, SEEK_SET, 0);
    size_t read = fread(buf, sizeof(uint8_t), len, bl->fp);
    return read;
}

uint32_t posix_flash_crc(bootloader_state_t* bl_state, uint32_t address, size_t len) {
    return 0;
}

void  posix_set_timeout(bootloader_state_t* bl_state, uint32_t timeout_ms) {
    return;
}

void posix_jump(bootloader_state_t* bl_state, size_t address) {
    exit(0);
}
