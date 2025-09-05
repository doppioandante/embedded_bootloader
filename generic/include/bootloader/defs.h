#pragma once

#include <stdint.h>
#include <stddef.h>

typedef enum {
    BOOTLOADER_STATE_UNINIT,
    BOOTLOADER_STATE_IDLE,
    BOOTLOADER_STATE_WAIT_CMD,
    BOOTLOADER_STATE_ERASE,
    BOOTLOADER_STATE_WRITE,
    BOOTLOADER_STATE_READ,
    BOOTLOADER_STATE_VERIFY,
    BOOTLOADER_STATE_DONE,
    BOOTLOADER_STATE_FATAL,
} bootloader_state_id;

typedef enum {
    BOOTLOADER_ERROR_NONE,
    BOOTLOADER_COMM_ERROR,
    BOOTLOADER_ERROR_WRONG_CMD,
    BOOTLOADER_ERROR_INIT_ERROR,
    BOOTLOADER_ERROR_IDLE_TIMEOUT,
    BOOTLOADER_ERROR_CMD_TIMEOUT,
    BOOTLOADER_ERROR_WRITE_TIMEOUT,
    BOOTLOADER_ERROR_WRITE_ERROR,
    BOOTLOADER_ERROR_READ_ERROR,
    BOOTLOADER_ERROR_CRC_ERROR,
    BOOTLOADER_JUMP_ERROR,
} bootloader_error_id;

typedef enum {
    BOOTLOADER_ACTION_SET_ADDRESS,
    BOOTLOADER_ACTION_WRITE,
    BOOTLOADER_ACTION_READ,
    BOOTLOADER_ACTION_COMPUTE_CRC,
    BOOTLOADER_ACTION_JUMP_ADDRESS,
} bootloader_action_id;


typedef struct {
    bootloader_action_id action;
    union {
        struct {
            size_t address;
        } SetAddress;
        struct {
            const uint8_t* buf;
            size_t len;
        } Write;
        struct {
            size_t address;
            uint8_t* buf;
            size_t len;
        } Read;
        struct {
            size_t len;
        } ComputeCrc;
        struct {
            size_t address;
        } JumpAddress;
    };
} bootloader_action_t;

