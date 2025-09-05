#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "defs.h"

typedef struct _bootloader_comm_t bootloader_comm_t;

typedef bool(*BootloaderCommReadActionFcn)(bootloader_comm_t* comm, bootloader_action_t* action);
typedef bool(*BootloaderCommSendDataFcn)(bootloader_comm_t* comm, uint8_t* data, size_t len);
typedef bool(*BootloaderCommSendCrcFcn)(bootloader_comm_t* comm, uint32_t crc);
typedef bool(*BootloaderCommSendAckFcn)(bootloader_comm_t* comm);
typedef bool(*BootloaderCommSendBootloaderState)(bootloader_comm_t* comm, bootloader_state_id state);
typedef bool(*BootloaderCommSendBootloaderError)(bootloader_comm_t* comm, bootloader_error_id err);

struct _bootloader_comm_t {
    BootloaderCommReadActionFcn _readAction;
    BootloaderCommSendDataFcn _sendData;
    BootloaderCommSendCrcFcn _sendCrc;
    BootloaderCommSendAckFcn _sendAck;
    BootloaderCommSendBootloaderState _sendState;
    BootloaderCommSendBootloaderError _sendError;
};

bool bcomm_receive_action(bootloader_comm_t* comm, bootloader_action_t* action);
bool bcomm_send_data(bootloader_comm_t* comm, uint8_t* data, size_t len);
bool bcomm_send_crc(bootloader_comm_t* comm, uint32_t crc);
bool bcomm_send_ack(bootloader_comm_t* comm);
bool bcomm_send_bootloader_state(bootloader_comm_t* comm, bootloader_state_id state);
bool bcomm_send_bootloader_error(bootloader_comm_t* comm, bootloader_error_id err);
