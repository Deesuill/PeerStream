import socket
import struct
import time
import sys

HOST = "127.0.0.1"
PORT = 5000

MAGIC = 0x50535650
VERSION = 1

TEXT = 0x01
PING = 0x02
PONG = 0x03

def packet(message_type, payload):
    header = struct.pack("!IBBI", MAGIC, VERSION, message_type, len(payload))

    return header + payload

def receive_exact(sock, size):
    data = bytearray()

    while len(data) < size:
        chunk = sock.recv(size - len(data))

        if not chunk:
            raise ConnectionError("Peer disconnected")

        data.extend(chunk)

    return bytes(data)

mode = sys.argv[1] if len(sys.argv) > 1 else "normal"

with socket.create_connection((HOST, PORT)) as sock:
    sock.settimeout(5)

    if mode == "invalid":
        print("Sending invalid magic number")

        invalid_header = struct.pack("!IBBI", 0xDEADBEEF, VERSION, TEXT, 0)

        sock.sendall(invalid_header)

        assert sock.recv(1) == b""
        print("PASS: Invalid packet rejected")
    elif mode == "oversized":
        print("Sending oversized payload header")

        invalid_header = struct.pack("!IBBI", MAGIC, VERSION, TEXT, 0xFFFFFFFF)

        sock.sendall(invalid_header)

        assert sock.recv(1) == b""
        print("PASS: Oversized payload rejected")
    else:
        print("Test 1: Normal message")
        sock.sendall(packet(TEXT, b"Hello from Python"))
        time.sleep(1)

        print("Test 2: Multiple messages together")
        sock.sendall(packet(TEXT, b"Message A") + packet(TEXT, b"Message B") + packet(TEXT, b"Message C"))
        time.sleep(1)

        print("Test 3: Fragmented message")
        data = packet(TEXT, b"Fragmented message reconstructed")
        sock.sendall(data[:5])
        time.sleep(1)
        sock.sendall(data[5:12])
        time.sleep(1)
        sock.sendall(data[12:])
        time.sleep(1)

        print("Test 4: Unicode and newline")
        sock.sendall(packet(TEXT, "Zdravo! čćšđž\nSecond line".encode("utf-8")))

        print("Test 5: PING/PONG")
        token = struct.pack("!Q", 12345678)
        sock.sendall(packet(PING, token))
        header = receive_exact(sock, 10)
        magic, version, msg_type, size = struct.unpack("!IBBI", header)

        assert magic == MAGIC
        assert version == VERSION
        assert msg_type == PONG
        assert size == len(token)

        response = receive_exact(sock, size)

        assert response == token

        print("PASS: Correct PONG received")
        print("Check GUI for the seven text messages.")
