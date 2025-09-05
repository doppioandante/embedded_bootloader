from protocol import BootloaderClient

if __name__ == "__main__":
    client_id = 0xDE
    timeout = 1.0
    client = BootloaderClient(channel="vcan", bustype="socketcan", client_id=client_id, timeout=timeout)

    try:
        target_addr = 0x00000
        print("Invio PROG_START -> 0x%06X" % target_addr)
        client.prog_start(target_addr)

        data = bytes(range(0, 256))  # dati d'esempio
        print("Scrivo %d bytes..." % len(data))
        client.write_data(data)

        # richiedo CRC dell'area appena scritta
        #crc = client.read_crc(len(data), timeout=2.0)
        #print("CRC ricevuto:", crc)

        client.jump(target_addr)

    finally:
        client.close()

