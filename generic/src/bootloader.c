#include <bootloader/bootloader_comm.h>
#include <bootloader/bootloader.h>
#include <bootloader/defs.h>
#include <stdbool.h>
#include <memory.h>
#include <stdio.h>

static void state_transition(bootloader_state_t* bl, bootloader_state_id new_state);
static bool has_error(bootloader_state_t* bl);
static void clear_error(bootloader_state_t* bl);
static bool write_chunk_memory(bootloader_state_t* bl);
static bool send_error(bootloader_state_t* bl, bootloader_error_id err);
static bool send_state_transition(bootloader_state_t* bl, bootloader_state_id old, bootloader_state_id new);

#define CHECK_STATE(cond) \
  { \
    if (!(cond)) { \
      send_error(bl, BOOTLOADER_ERROR_WRONG_CMD); \
      bl->last_error = BOOTLOADER_ERROR_WRONG_CMD; \
      return; \
    } \
  } 

#define CHECK_STATE_RET(cond, ret) \
  { \
    if (!(cond)) { \
      send_error(bl, BOOTLOADER_ERROR_WRONG_CMD); \
      bl->last_error = BOOTLOADER_ERROR_WRONG_CMD; \
      return (ret); \
    } \
  } 


void bootloader_init(bootloader_state_t* bl, bootloader_comm_t* comm, uint8_t* chunk_memory, size_t chunk_size, bool need_erase) {
    bl->comm = comm;

    bl->chunk = chunk_memory;
    bl->chunk_size = chunk_size;
    bl->chunk_used = 0;
    bl->need_erase = need_erase;
    bl->first_write_done = false;
    bl->_errorCb = NULL;
    bl->_stateTransCb = NULL;

    bl->state = BOOTLOADER_STATE_UNINIT;

    bl->_setTimeoutFcn(bl, 1000);
    if (has_error(bl)) {
        state_transition(bl, BOOTLOADER_STATE_FATAL);
    }

    state_transition(bl, BOOTLOADER_STATE_IDLE);
}

bootloader_error_id bootloader_get_error(const bootloader_state_t* bl) {
    return bl->last_error;
}

bootloader_state_id bootloader_get_state(const bootloader_state_t* bl) {
    return bl->state;
}

void bootloader_process_action(bootloader_state_t* st, bootloader_action_t* action) {
    bootloader_comm_t* comm = st->comm;

    bool ok = true;
    switch (action->action) {
        case BOOTLOADER_ACTION_SET_ADDRESS: {
            bootloader_set_address(st, action->JumpAddress.address);
            break;
        }
        case BOOTLOADER_ACTION_WRITE: {
            bootloader_write(st, action->Write.buf, action->Write.len);
            break;
        }
        case BOOTLOADER_ACTION_READ: {
            size_t read = bootloader_read(st, action->Read.address, action->Read.buf, action->Read.len);
            ok = bcomm_send_data(comm, action->Read.buf, read);
            break;
        }
        case BOOTLOADER_ACTION_COMPUTE_CRC: {
            uint32_t crc = bootloader_compute_crc(st, action->ComputeCrc.len);
            ok = bcomm_send_crc(comm, crc);
            break;
        }
        case BOOTLOADER_ACTION_JUMP_ADDRESS: {
            // send ack first, as jump will probably reset
            bcomm_send_ack(comm);
            bootloader_jump(st, action->JumpAddress.address);
            break;
        }
    }

    ok = ok && bcomm_send_ack(comm);
}


void bootloader_set_address(bootloader_state_t* bl, size_t address) {
    CHECK_STATE(
        bl->state == BOOTLOADER_STATE_IDLE ||
        bl->state == BOOTLOADER_STATE_WAIT_CMD);
    clear_error(bl);

    if (bl->chunk_used > 0) {
        write_chunk_memory(bl);
    }

    bl->address = address;
}

void bootloader_write(bootloader_state_t* bl, const uint8_t* buf, size_t len) {
    CHECK_STATE(bl->state == BOOTLOADER_STATE_WAIT_CMD)
    clear_error(bl);

    if (bl->chunk_used + len > bl->chunk_size) {
        if (!write_chunk_memory(bl))
            return;
    }

    if (len > bl->chunk_size) {
        send_error(bl, BOOTLOADER_ERROR_WRITE_ERROR);
        bl->last_error = BOOTLOADER_ERROR_WRITE_ERROR;
    } else {
        memcpy(&bl->chunk[bl->chunk_used], buf, len);
        bl->chunk_used += len;
    }
}

size_t bootloader_read(bootloader_state_t* bl, size_t address, uint8_t* buf, size_t maxlen) {
    CHECK_STATE_RET(
        bl->state == BOOTLOADER_STATE_IDLE ||
        bl->state == BOOTLOADER_STATE_WAIT_CMD, 0);
    clear_error(bl);
    size_t read = bl->_readDataFcn(bl, bl->address, buf, maxlen);
    if (!has_error(bl)) {
        if (read < maxlen) {
            send_error(bl, BOOTLOADER_ERROR_READ_ERROR);
            bl->last_error = BOOTLOADER_ERROR_READ_ERROR;
        }
    }

    state_transition(bl, BOOTLOADER_STATE_WAIT_CMD);
    return read;
}

uint32_t bootloader_compute_crc(bootloader_state_t* bl, size_t len) {
    CHECK_STATE_RET(bl->state == BOOTLOADER_STATE_WAIT_CMD, 0)
    clear_error(bl);

    return 0U;
}

void bootloader_jump(bootloader_state_t* bl, size_t address) {
    CHECK_STATE(
        bl->state == BOOTLOADER_STATE_IDLE ||
        bl->state == BOOTLOADER_STATE_WAIT_CMD)
    clear_error(bl);

    if (!write_chunk_memory(bl))
        return;

    state_transition(bl, BOOTLOADER_STATE_DONE);
    bl->_jumpFcn(bl, address);
    if (has_error(bl)) {
        state_transition(bl, BOOTLOADER_STATE_WAIT_CMD);
    }
}


void state_transition(bootloader_state_t* bl, bootloader_state_id new_state) {
    if (new_state != bl->state) {
        send_state_transition(bl, bl->state, new_state);
        bl->state  = new_state;
    }
}

bool has_error(bootloader_state_t* bl) {
    if (bl->last_error != BOOTLOADER_ERROR_NONE) {
        send_error(bl, bl->last_error);
        return true;
    }
    return false;
}

void clear_error(bootloader_state_t* bl) {
    bl->last_error = BOOTLOADER_ERROR_NONE;
}

bool write_chunk_memory(bootloader_state_t* bl) {
    if (bl->need_erase) {
        state_transition(bl, BOOTLOADER_STATE_ERASE);
        bl->_eraseFcn(bl, bl->address);
        if (has_error(bl)) {
            state_transition(bl, BOOTLOADER_STATE_WAIT_CMD);
            return false;
        }
        else {
            bl->need_erase = false;
        }
    }
    state_transition(bl, BOOTLOADER_STATE_WRITE);
    size_t written = bl->_writeDataFcn(bl, bl->address, bl->chunk, bl->chunk_used);
    if (written < bl->chunk_used) {
        bl->last_error = BOOTLOADER_ERROR_WRITE_ERROR;
    }
    bool res = !has_error(bl);
    state_transition(bl, BOOTLOADER_STATE_WAIT_CMD);

    bl->chunk_used = 0;
    return res;
}

bool send_error(bootloader_state_t* bl, bootloader_error_id err) {
    if (bl->_errorCb) {
        bl->_errorCb(bl, err);
    }
    return bcomm_send_bootloader_error(bl->comm, err);
}

bool send_state_transition(bootloader_state_t* bl, bootloader_state_id old, bootloader_state_id new) {
    if (bl->_stateTransCb) {
        bl->_stateTransCb(bl, old, new);
    }
    return bcomm_send_bootloader_state(bl->comm, new);
}
