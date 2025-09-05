#include <bootloader/bootloader_comm.h>

bool bcomm_receive_action(bootloader_comm_t* comm, bootloader_action_t* action) {
    return comm->_readAction(comm, action);
}
bool bcomm_send_data(bootloader_comm_t* comm, uint8_t* data, size_t len) {
    return comm->_sendData(comm, data, len);
}
bool bcomm_send_crc(bootloader_comm_t* comm, uint32_t crc) {
    return comm->_sendCrc(comm, crc);
}
bool bcomm_send_ack(bootloader_comm_t* comm) {
    return comm->_sendAck(comm);
}
bool bcomm_send_bootloader_state(bootloader_comm_t* comm, bootloader_state_id state) {
    return comm->_sendState(comm, state);
}
bool bcomm_send_bootloader_error(bootloader_comm_t* comm, bootloader_error_id err) {
    return comm->_sendError(comm, err);
}
