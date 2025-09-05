#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include <pthread.h>
#include <poll.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/can.h>
#include <linux/can/raw.h>

bool can_init_socket(int* handle, const char* ifn_name) {
    struct sockaddr_can addr;
    struct ifreq ifr;

    assert(strlen(ifn_name) < IF_NAMESIZE);
    *handle = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (*handle < 0) {
        return false;
    }

    strncpy(ifr.ifr_name, ifn_name, IF_NAMESIZE);
    if (ioctl(*handle, SIOCGIFINDEX, &ifr) != 0) {
        return false;
    }

    addr.can_ifindex = ifr.ifr_ifindex;
    addr.can_family  = AF_CAN;
    if (bind(*handle, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        return false;
    }

    return true;
}

bool can_send_message(int handle, uint32_t addr, const uint8_t* data, uint8_t length) {
    struct can_frame frame;
    frame.can_id = addr;
    memcpy(frame.data, data, length);
    frame.len = length;

    int res = write(handle, &frame, sizeof(frame));

    return res == 0;
}

bool can_read_message(int handle, uint32_t* addr, uint8_t* data, uint8_t* length) {
    struct can_frame frame;
    size_t nbytes = read(handle, &frame, sizeof(struct can_frame));
    if (nbytes > 0) {
        *addr = frame.can_id,
        memcpy(data, frame.data, frame.len);
        *length = frame.len;
        return true;
    }
    return false;
}

