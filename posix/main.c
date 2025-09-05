#include <stdio.h>
#include "bootloader.h"


#define MEMORY_SIZE (128U)
static uint8_t memory[MEMORY_SIZE];

int main() {
    bootloader_state_t* bl = create_posix_bootloader("memory.txt", memory, MEMORY_SIZE, 0xDE);

    if (!bl) {
        puts("Cannot create bootloader");
        return 1;
    }

    while (true) {
        bootloader_action_t action;
        bcomm_receive_action(bl->comm, &action);
        bootloader_process_action(bl, &action); 
    }
}
