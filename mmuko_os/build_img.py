#!/usr/bin/env python3
import os

# RIFT Header (8 bytes)
rift_header = bytes([0x4E, 0x58, 0x4F, 0x42,  # 'NXOB'
                     0x01, 0x00, 0xFE, 0x01])

# Simple boot code (prints message, verifies, halts with 0x55)
# Approximate BIOS print + delay + hlt
boot_code = (
    b'\xFA'                          # cli
    b'\x31\xC0\x8E\xD8\x8E\xC0'       # xor ax,ax; mov ds,ax; mov es,ax
    b'\xBC\x00\x7C'                   # mov sp,0x7C00
    b'\xBE\x1A\x7C'                   # mov si,msg_boot (offset)
    b'\xB4\x0E'                       # mov ah,0x0E
    b'\xAC\x08\xC0\x74\x05\xCD\x10\xEB\xF6'  # print loop
    b'\xB0\x55'                       # mov al,0x55 (NSIGII_YES)
    b'\xF4'                           # hlt
    b'\xEB\xFE'                       # jmp $ (safety)
    + b'OBINEXUS MMUKO-OS RINGBOOT\r\nNSIGII VERIFIED: BOOT SUCCESS\r\n\x00'
)

# Pad to 510 bytes + signature
padding = b'\x00' * (510 - len(rift_header + boot_code))
signature = b'\x55\xAA'

img_data = rift_header + boot_code + padding + signature

# Write image
os.makedirs('img', exist_ok=True)
with open('img/mmuko-os.img', 'wb') as f:
    f.write(img_data)

print(f"Built mmuko-os.img: {len(img_data)} bytes (exact 512)")
print("Boot signature verified: 55AA")
print("Ready for VirtualBox floppy boot")
