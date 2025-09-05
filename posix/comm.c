#include <bootloader/bootloader_comm.h>
#include "can.h"

typedef struct {
    bootloader_comm_t comm;
    int sock;
} posix_bootloader_comm_t;

static bool can_read_action(bootloader_comm_t* comm, bootloader_action_t* action);
static bool can_send_data(bootloader_comm_t* comm, uint8_t* data, size_t len);
static bool can_send_crc(bootloader_comm_t* comm, uint32_t crc);
static bool can_send_ack(bootloader_comm_t* comm);
static bool can_send_state(bootloader_comm_t* comm, bootloader_state_id state);
static bool can_send_error(bootloader_comm_t* comm, bootloader_error_id err);

#define CAN_BL_PROG_START      ((0x00 << 5) | (0x10))
#define CAN_BL_WRITE_DATA      ((0x01 << 5) | (0x10))
#define CAN_BL_READ_DATA       ((0x02 << 5) | (0x10))
#define CAN_BL_JUMP_ADDR       ((0x03 << 5) | (0x10))
#define CAN_BL_READ_CRC        ((0x04 << 5) | (0x10))
#define CAN_BL_STATUS          ((0x05 << 5) | (0x10))
#define CAN_BL_DATA_RESP       ((0x06 << 5) | (0x10))
#define CAN_BL_ACK             ((0x07 << 5) | (0x10))

bootloader_comm_t* create_posix_can_comm() {
    static posix_bootloader_comm_t bl;
    static bool init = false;
    if (!init) {
        if (!can_init_socket(&bl.sock, "vcan")) {
            return NULL;
        }
        init = true;

        bl.comm._readAction = can_read_action;
        bl.comm._sendAck = can_send_ack;
        bl.comm._sendCrc = can_send_crc;
        bl.comm._sendData = can_send_data;
        bl.comm._sendError = can_send_error;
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

    switch (addr) {
        case CAN_BL_PROG_START: {
        }
        case CAN_BL_WRITE_DATA: {
        }
        case CAN_BL_READ_DATA: {
        }
        case CAN_BL_READ_CRC: {
        }
        case CAN_BL_JUMP_ADDR: {
        }
    }

    return true;
}

bool can_send_data(bootloader_comm_t* comm, uint8_t* data, size_t len) {
    return false;
}
bool can_send_crc(bootloader_comm_t* comm, uint32_t crc) {
    return false;
}
bool can_send_ack(bootloader_comm_t* comm) {
    return false;
}
bool can_send_state(bootloader_comm_t* comm, bootloader_state_id state) {
    return false;
}
bool can_send_error(bootloader_comm_t* comm, bootloader_error_id err) {
    return false;
}
