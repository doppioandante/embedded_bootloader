#pragma once

#include <bootloader/bootloader.h>

bootloader_state_t* create_posix_bootloader(const char* filename, uint8_t* buffer, size_t buffer_size, uint8_t id);
