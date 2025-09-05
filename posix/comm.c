#include <bootloader/bootloader_comm.h>
#include "bootloader/defs.h"
#include "can.h"
#include <memory.h>

static char comm_buf[16];
static bootloader_state_id comm_state = BOOTLOADER_STATE_UNINIT;
static bootloader_error_id comm_err = BOOTLOADER_ERROR_NONE;

typedef struct {
    bootloader_comm_t comm;
    int sock;
    uint8_t id;
} posix_bootloader_comm_t;

static bool can_read_action(bootloader_comm_t* comm, bootloader_action_t* action);
static bool can_send_data(bootloader_comm_t* comm, uint8_t* data, size_t len);
static bool can_send_crc(bootloader_comm_t* comm, uint32_t crc);
static bool can_send_ack(bootloader_comm_t* comm);
static bool can_send_state(bootloader_comm_t* comm, bootloader_state_id state);
static bool can_send_error(bootloader_comm_t* comm, bootloader_error_id err);

static void bl_prog_start(uint8_t* buf, uint8_t len, bootloader_action_t* action);
static void bl_write_data(uint8_t* buf, uint8_t len, bootloader_action_t* action);
static void bl_read_data(uint8_t* buf, uint8_t len, bootloader_action_t* action);
static void bl_read_crc(uint8_t* buf, uint8_t len, bootloader_action_t* action);
static void bl_jump(uint8_t* buf, uint8_t len, bootloader_action_t* action);

#define CAN_BL_PROG_START      ((0x00 << 5) | (0x10))
#define CAN_BL_WRITE_DATA      ((0x01 << 5) | (0x10))
#define CAN_BL_READ_DATA       ((0x02 << 5) | (0x10))
#define CAN_BL_JUMP_ADDR       ((0x03 << 5) | (0x10))
#define CAN_BL_READ_CRC        ((0x04 << 5) | (0x10))
#define CAN_BL_STATUS          ((0x05 << 5) | (0x10))
#define CAN_BL_DATA_RESP       ((0x06 << 5) | (0x10))
#define CAN_BL_ACK             ((0x07 << 5) | (0x10))

bootloader_comm_t* create_posix_can_comm(uint8_t id) {
    static posix_bootloader_comm_t bl;
    static bool init = false;
    if (!init) {
        if (!can_init_socket(&bl.sock, "vcan")) {
            return NULL;
        }

        bl.id = id;
        bl.comm._readAction = can_read_action;
        bl.comm._sendAck = can_send_ack;
        bl.comm._sendCrc = can_send_crc;
        bl.comm._sendData = can_send_data;
        bl.comm._sendError = can_send_error;
        bl.comm._sendState = can_send_state;
        init = true;
    }

    return (bootloader_comm_t*) &bl;
}

bool can_read_action(bootloader_comm_t* comm, bootloader_action_t* action) {
    posix_bootloader_comm_t* pcomm = (posix_bootloader_comm_t*)comm;

    uint32_t addr;
    uint8_t msg[8];
    uint8_t len;

    if (!can_read_message(pcomm->sock, &addr, msg, &len))
        return false;

    // todo: check id

    switch (addr) {
        case CAN_BL_PROG_START: {
            bl_prog_start(msg, len, action);
            break;
        }
        case CAN_BL_WRITE_DATA: {
            bl_write_data(msg, len, action);
            break;
        }
        case CAN_BL_READ_DATA: {
            bl_read_data(msg, len, action);
            break;
        }
        case CAN_BL_READ_CRC: {
            bl_read_crc(msg, len, action);
            break;
        }
        case CAN_BL_JUMP_ADDR: {
            bl_jump(msg, len, action);
            break;
        }
    }

    return true;
}

bool can_send_data(bootloader_comm_t* comm, uint8_t* data, size_t len) {
    posix_bootloader_comm_t* pcomm = (posix_bootloader_comm_t*)comm;

    uint8_t payload[8];
    size_t to_write = len;
    payload[0] = pcomm->id;

    while (to_write > 7) {
        memcpy(&payload[1], data, 7);

        can_send_message(pcomm->sock, CAN_BL_DATA_RESP, payload, 8);

        to_write -= 7;
        data += 7;
    }
    if (to_write > 0) {
        memcpy(&payload[1], data, to_write);
        can_send_message(pcomm->sock, CAN_BL_DATA_RESP, payload, to_write + 1);
    }

    return true;
}

bool can_send_crc(bootloader_comm_t* comm, uint32_t crc) {
    posix_bootloader_comm_t* pcomm = (posix_bootloader_comm_t*)comm;

    uint8_t payload[8] = {0};
    payload[0] = pcomm->id;

    can_send_message(pcomm->sock, CAN_BL_DATA_RESP, payload, 5);
    return true;
}

bool can_send_ack(bootloader_comm_t* comm) {
    posix_bootloader_comm_t* pcomm = (posix_bootloader_comm_t*)comm;

    uint8_t payload[1] = {0};
    payload[0] = pcomm->id;

    can_send_message(pcomm->sock, CAN_BL_ACK, payload, 1);
    return true;
}

bool can_send_state(bootloader_comm_t* comm, bootloader_state_id state) {
    posix_bootloader_comm_t* pcomm = (posix_bootloader_comm_t*)comm;
    comm_state = state;

    uint8_t payload[3] = {0};
    payload[0] = pcomm->id;
    payload[1] = comm_state;
    payload[2] = comm_err;


    can_send_message(pcomm->sock, CAN_BL_STATUS, payload, 3);
    return true;
}
bool can_send_error(bootloader_comm_t* comm, bootloader_error_id err) {
    posix_bootloader_comm_t* pcomm = (posix_bootloader_comm_t*)comm;
    comm_err = err;

    uint8_t payload[3] = {0};
    payload[0] = pcomm->id;
    payload[1] = comm_state;
    payload[2] = comm_err;


    can_send_message(pcomm->sock, CAN_BL_STATUS, payload, 3);
    return true;
}

uint32_t uint32_from_b3(uint8_t buf[3]) {
    return buf[0] | (buf[1] << 8) | (buf[2] << 16);
}

void bl_prog_start(uint8_t* buf, uint8_t len, bootloader_action_t* action) {
    uint32_t addr = uint32_from_b3(&buf[1]);

    action->action = BOOTLOADER_ACTION_SET_ADDRESS;
    action->SetAddress.address = addr;

}
void bl_write_data(uint8_t* buf, uint8_t len, bootloader_action_t* action) {
    memcpy(comm_buf, &buf[1], len-1);
    action->action = BOOTLOADER_ACTION_WRITE;
    action->Write.buf = (const uint8_t*)comm_buf;
    action->Write.len = len - 1;
}
void bl_read_data(uint8_t* buf, uint8_t len, bootloader_action_t* action) {
    uint32_t read_size = uint32_from_b3(&buf[1]);

    action->action = BOOTLOADER_ACTION_READ;
    action->Read.buf = comm_buf;
    action->Read.len = read_size;
}
void bl_read_crc(uint8_t* buf, uint8_t len, bootloader_action_t* action) {
    uint32_t read_size = uint32_from_b3(&buf[1]);

    action->action = BOOTLOADER_ACTION_COMPUTE_CRC;
    action->ComputeCrc.len = read_size;
}

void bl_jump(uint8_t* buf, uint8_t len, bootloader_action_t* action) {
    uint32_t addr = uint32_from_b3(&buf[1]);

    action->action = BOOTLOADER_ACTION_JUMP_ADDRESS;
    action->JumpAddress.address = addr;
}
