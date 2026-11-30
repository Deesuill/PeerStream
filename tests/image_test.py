
import socket
import struct
import sys
import time

HOST = "127.0.0.1"
PORT = 5000

MAGIC = 0x50535650
VERSION = 1

IMAGE = 0x10
TEXT = 0x01
RGB24 = 0x01


def packet(message_type, payload):
    return struct.pack(
        "!IBBI",
        MAGIC,
        VERSION,
        message_type,
        len(payload)
    ) + payload


width = 321
height = 240

pixels = bytearray()

# Generate a four-color test image.
for y in range(height):
    for x in range(width):

        if y < height // 2:
            if x < width // 2:
                color = (255, 0, 0)
            else:
                color = (0, 255, 0)
        else:
            if x < width // 2:
                color = (0, 0, 255)
            else:
                color = (255, 255, 255)

        pixels.extend(color)


mode = sys.argv[1] if len(sys.argv) > 1 else "normal"

metadata = struct.pack(
    "!IIB",
    width,
    height,
    RGB24
)

payload = metadata + pixels

if mode == "invalid":
    # Remove one pixel byte to invalidate the image.
    payload = payload[:-1]

data = packet(IMAGE, payload)

with socket.create_connection((HOST, PORT)) as sock:
    sock.settimeout(5)

    if mode == "invalid":
        print("Sending malformed image")

        sock.sendall(data)

        try:
            assert sock.recv(1) == b""
        except ConnectionResetError:
            pass

        print("PASS: Malformed image rejected")

    else:
        sock.sendall(
            packet(TEXT, b"Sending raw RGB24 test image")
        )

        # Send the image in separate chunks.
        for offset in range(0, len(data), 4096):
            sock.sendall(data[offset:offset + 4096])

        sock.sendall(
            packet(TEXT, b"Image transfer completed")
        )

        print("Image dimensions:", width, "x", height)
        print("Pixel bytes:", len(pixels))
        print("Payload bytes:", len(payload))
        print("Total packet bytes:", len(data))

        time.sleep(1)

        print("Check the PeerStream GUI.")
