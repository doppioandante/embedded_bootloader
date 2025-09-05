#!/usr/bin/env python3
"""
Bootloader CAN client (python-can)
Semplice, flessibile, frammentazione automatica dei payload.

Requirement:
    pip install python-can
"""

import time
import struct
from typing import Optional, List
import can
import logging

log = logging.getLogger("bl_client")
logging.basicConfig(level=logging.INFO)

# CAN message IDs (come nel codice C)
CAN_BL_PROG_START = ((0x00 << 5) | (0x10))
CAN_BL_WRITE_DATA = ((0x01 << 5) | (0x10))
CAN_BL_READ_DATA  = ((0x02 << 5) | (0x10))
CAN_BL_JUMP_ADDR  = ((0x03 << 5) | (0x10))
CAN_BL_READ_CRC   = ((0x04 << 5) | (0x10))
CAN_BL_STATUS     = ((0x05 << 5) | (0x10))
CAN_BL_DATA_RESP  = ((0x06 << 5) | (0x10))
CAN_BL_ACK        = ((0x07 << 5) | (0x10))


def _pack_3byte_be(value: int) -> bytes:
    """Restituisce 3 byte big-endian per indirizzi/length (0..0xFFFFFF)."""
    return value.to_bytes(4, 'big')[1:4]  # prende gli ultimi 3 byte di un 4-byte BE


def _chunks7(data: bytes):
    """Yield chunks di massimo 7 byte (payload[0] è riservato all'id)."""
    for i in range(0, len(data), 7):
        yield data[i:i+7]


class BootloaderClient:
    def __init__(self, bus: Optional[can.Bus] = None, channel: str = "vcan0",
                 bustype: str = "socketcan", bitrate: int = 500000,
                 client_id: int = 0x01, timeout: float = 1.0):
        """
        Se non passi un can.Bus, il client crea un bus con i parametri forniti.
        client_id: primo byte dei payload inviati (0..255).
        timeout: default recv timeout in secondi.
        """
        self.client_id = client_id & 0xFF
        self.timeout = timeout

        if bus is not None:
            self.bus = bus
        else:
            self.bus = can.Bus(channel=channel, bustype=bustype, bitrate=bitrate)

        log.info("BootloaderClient inizializzato (channel=%s, bustype=%s, client_id=0x%02X)",
                 channel, bustype, self.client_id)

    def _send(self, arb_id: int, data: bytes):
        """Invia un singolo frame (data tipo bytes, lunghezza 1..8)."""
        if not (1 <= len(data) <= 8):
            raise ValueError("data length must be 1..8 bytes")
        msg = can.Message(arbitration_id=arb_id, data=data, is_extended_id=False)
        try:
            self.bus.send(msg)
            log.debug("Sent ID 0x%03X data=%s", arb_id, data.hex())
        except can.CanError as e:
            log.error("Errore invio CAN: %s", e)
            raise

    def wait_for_message(self, arb_id: Optional[int] = None, timeout: Optional[float] = None) -> Optional[can.Message]:
        """Riceve un frame (opzionalmente filtrando per arb_id)."""
        t0 = time.time()
        tout = timeout if timeout is not None else self.timeout
        while True:
            remaining = max(0.0, tout - (time.time() - t0))
            if remaining <= 0:
                return None
            msg = self.bus.recv(timeout=remaining)
            if msg is None:
                return None
            if arb_id is None or msg.arbitration_id == arb_id:
                log.debug("Recv ID 0x%03X data=%s", msg.arbitration_id, msg.data.hex())
                return msg
            # altrimenti continua a leggere

    def wait_for_ack(self, expected_device_id: Optional[int] = None, timeout: Optional[float] = None) -> bool:
        """Aspetta un ACK (CAN_BL_ACK) dal device. Ritorna True su ricezione."""
        msg = self.wait_for_message(CAN_BL_ACK, timeout)
        if not msg:
            return False
        if expected_device_id is not None and msg.data and msg.data[0] != expected_device_id:
            log.debug("ACK da device %02X ma atteso %02X", msg.data[0], expected_device_id)
            return False
        return True

    def wait_for_status(self, timeout: Optional[float] = None):
        """Aspetta un frame STATUS e ritorna (device_id, state, error) oppure None."""
        msg = self.wait_for_message(CAN_BL_STATUS, timeout)
        if not msg or len(msg.data) < 3:
            return None
        device_id = msg.data[0]
        state = msg.data[1]
        err = msg.data[2]
        return device_id, state, err

    def prog_start(self, address: int):
        """Invia comando PROG_START con address (24-bit)."""
        payload = bytes([self.client_id]) + _pack_3byte_be(address)
        self._send(CAN_BL_PROG_START, payload)
        if not self.wait_for_ack(timeout=0.5): log.warning("No ACK")


    def write_data(self, data: bytes):
        """
        Invia dati al device; si occupa di frammentare in chunk di 7 byte (+1 byte client_id).
        Ogni frame viene inviato come CAN_BL_WRITE_DATA con payload[0]=client_id.
        """
        if not data:
            return
        for chunk in _chunks7(data):
            payload = bytes([self.client_id]) + chunk
            self._send(CAN_BL_WRITE_DATA, payload)
            # opzionale: aspettare ACK fra i pacchetti? qui NON forziamo, ma puoi abilitare se il firmware lo richiede
            if not self.wait_for_ack(timeout=0.5): log.warning("No ACK")

    def read_data(self, length: int, expected_device_id: Optional[int] = None, timeout: Optional[float] = None) -> bytes:
        """
        Richiede read di 'length' bytes; invia la richiesta e raccoglie CAN_BL_DATA_RESP fino a ottenere length bytes.
        """
        if length <= 0:
            return b""
        payload = bytes([self.client_id]) + _pack_3byte_be(length)
        self._send(CAN_BL_READ_DATA, payload)

        collected = bytearray()
        t0 = time.time()
        tout = timeout if timeout is not None else self.timeout
        while len(collected) < length:
            remaining = max(0.0, tout - (time.time() - t0))
            if remaining <= 0:
                log.warning("Timeout while waiting for data (got %d/%d)", len(collected), length)
                break
            msg = self.wait_for_message(CAN_BL_DATA_RESP, remaining)
            if not msg:
                break
            # msg.data[0] = device id; rest are data bytes
            if expected_device_id is not None and msg.data and msg.data[0] != expected_device_id:
                log.debug("Ignoro DATA_RESP da device %02X (atteso %02X)", msg.data[0], expected_device_id)
                continue
            chunk = bytes(msg.data[1:])  # può avere lunghezza variabile
            collected.extend(chunk)

        if not self.wait_for_ack(timeout=0.5): log.warning("No ACK")
        return bytes(collected[:length])

    def read_crc(self, length: int, expected_device_id: Optional[int] = None, timeout: Optional[float] = None) -> Optional[int]:
        """
        Richiede compute CRC su 'length' byte; attende un DATA_RESP o STATUS che contenga il CRC.
        Il C originale invia un payload di 5 byte (id + 4) idealmente; qui interpretiamo payload[1:5] come uint32 BE.
        Ritorna int crc oppure None.
        """
        payload = bytes([self.client_id]) + _pack_3byte_be(length)
        self._send(CAN_BL_READ_CRC, payload)
        if not self.wait_for_ack(timeout=0.5): log.warning("No ACK")

    def jump(self, address: int):
        """Invia comando JUMP_ADDRESS (24-bit)."""
        payload = bytes([self.client_id]) + _pack_3byte_be(address)
        self._send(CAN_BL_JUMP_ADDR, payload)
        if not self.wait_for_ack(timeout=0.5): log.warning("No ACK")

    def close(self):
        try:
            self.bus.shutdown()
        except Exception:
            pass

