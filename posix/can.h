#pragma once

#include <stdbool.h>
#include <stdint.h>

bool can_init_socket(int* handle, const char* ifn_name);
bool can_send_message(int handle, uint32_t addr, const uint8_t* data, uint8_t length);
bool can_read_message(int handle, uint32_t* addr, uint8_t* data, uint8_t* length);
