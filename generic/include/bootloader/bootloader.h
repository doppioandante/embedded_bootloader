#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "defs.h"
#include "bootloader_comm.h"

typedef struct _bootloader_state_t bootloader_state_t;

typedef void (*BootloaderStateTransCb)(bootloader_state_t* bl, bootloader_state_id last_state, bootloader_state_id new_state);
typedef void (*BootloaderErrorCb)(bootloader_state_t* bl, bootloader_error_id error);
typedef void (*BootloaderEraseFcn)(bootloader_state_t* bl_state, size_t address);
typedef size_t (*BootloaderWriteDataFcn)(bootloader_state_t* bl_state, size_t address, const uint8_t* data, size_t len);
typedef size_t (*BootloaderReadDataFcn)(bootloader_state_t* bl_state, size_t address, uint8_t* buf, size_t len);
typedef uint32_t (*BootloaderVerifyCrcFcn)(bootloader_state_t* bl_state, uint32_t address, size_t len);
typedef void  (*BootloaderSetTimeoutFcn)(bootloader_state_t* bl_state, uint32_t timeout_ms);
typedef void (*BootloaderJumpFcn)(bootloader_state_t* bl_state, size_t address);

struct _bootloader_state_t {
    bootloader_comm_t *comm;

    bootloader_state_id state;
    bootloader_error_id last_error;
    uint8_t* chunk;
    size_t chunk_size;
    size_t chunk_used;
    size_t address;
    bool need_erase;
    bool first_write_done;

    BootloaderStateTransCb _stateTransCb;
    BootloaderErrorCb _errorCb;
    BootloaderEraseFcn _eraseFcn;
    BootloaderWriteDataFcn _writeDataFcn;
    BootloaderReadDataFcn _readDataFcn;
    BootloaderVerifyCrcFcn _verifyCrcFcn;
    BootloaderSetTimeoutFcn _setTimeoutFcn;
    BootloaderJumpFcn _jumpFcn;
};

void bootloader_init(bootloader_state_t* bl, bootloader_comm_t* comm, uint8_t* chunk_memory, size_t chunk_size, bool need_erase);
bootloader_error_id bootloader_get_error(const bootloader_state_t* bl);
bootloader_state_id bootloader_get_state(const bootloader_state_t* bl);
void bootloader_process_action(bootloader_state_t* st, bootloader_action_t* action);

// commands
void bootloader_set_address(bootloader_state_t* bl, size_t address);
void bootloader_write(bootloader_state_t* bl, const uint8_t* buf, size_t len);
size_t bootloader_read(bootloader_state_t* bl, size_t address, uint8_t* buf, size_t maxlen);
uint32_t bootloader_compute_crc(bootloader_state_t* bl, size_t len);
void bootloader_jump(bootloader_state_t* bl, size_t address);

