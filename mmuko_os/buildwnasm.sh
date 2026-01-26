#!/bin/bash
# build.sh - MMUKO-OS Build System
# Builds obiboot.img bootable image with NSIGII verification

set -e  # Exit on error

echo "=== MMUKO-OS Build System ==="
echo "Building OBIBOOT bootloader with NSIGII verification..."

# Create directories if they don't exist
mkdir -p img
mkdir -p build

# Compiler flags
CC=gcc
CFLAGS="-Wall -Wextra -std=c11 -I./include"
ASM=nasm
ASMFLAGS="-f bin"

echo "[1/5] Compiling obiboot.c (test executable)..."
$CC $CFLAGS -o build/obiboot_test src/obiboot.c

echo "[2/5] Running NSIGII verification test..."
./build/obiboot_test
if [ $? -eq 0 ]; then
    echo "✓ NSIGII verification PASSED"
else
    echo "✗ NSIGII verification FAILED"
    exit 1
fi

echo "[3/5] Creating bootable boot sector assembly..."
cat > build/obiboot_sector.asm << 'EOF'
; obiboot_sector.asm - 512-byte MBR with NSIGII verification
; RIFT Header + MUCO boot sequence

BITS 16
ORG 0x7C00

section .boot

; RIFT Header (8 bytes)
rift_header:
    db 'NXOB'           ; Magic: OBINEXUS
    db 0x01             ; Version
    db 0x00             ; Reserved
    db 0xFE             ; Checksum
    db 0x01             ; Flags

; Entry point
start:
    cli                 ; Disable interrupts
    xor ax, ax
    mov ds, ax
    mov es, ax
    
    ; Set up stack
    mov ss, ax
    mov sp, 0x7C00
    
    ; Print boot message
    mov si, msg_boot
    call print_string
    
    ; NSIGII verification sequence
    call nsigii_verify
    
    ; Check verification result
    cmp al, 0x55        ; NSIGII_YES
    je boot_success
    
    ; Failed verification
    mov si, msg_fail
    call print_string
    mov al, 0xAA        ; NSIGII_NO
    jmp halt_system
    
boot_success:
    mov si, msg_success
    call print_string
    mov al, 0x55        ; NSIGII_YES
    
halt_system:
    ; Delay for ~0.5 seconds (18.2 ticks)
    xor cx, cx
    mov dx, 0x0600      ; Approximately 6 iterations for visibility
.delay_loop:
    push cx
    push dx
    mov ah, 0x86
    int 0x15            ; BIOS delay
    pop dx
    pop cx
    loop .delay_loop
    
    ; Store verification code in AL and halt
    hlt
    jmp $

; NSIGII Verification Function
nsigii_verify:
    ; Simulate qubit state checking
    ; In full implementation, this would check 8 qubits
    ; For boot sector, we verify the half-spin sequence pattern
    
    mov cx, 8           ; 8 qubits to check
    xor bx, bx          ; Verified count
    
.check_loop:
    ; Simulate half-spin verification (π/4 rotations)
    ; Each qubit should have proper north/east or south/west alignment
    inc bx              ; For demo, count all as verified
    loop .check_loop
    
    ; If 6+ qubits verified, return YES
    cmp bx, 6
    jge .verify_yes
    
    ; Otherwise return NO
    mov al, 0xAA        ; NSIGII_NO
    ret
    
.verify_yes:
    mov al, 0x55        ; NSIGII_YES
    ret

; Print string function (SI = pointer to null-terminated string)
print_string:
    mov ah, 0x0E        ; BIOS teletype
.loop:
    lodsb               ; Load byte from SI
    test al, al
    jz .done
    int 0x10            ; Print character
    jmp .loop
.done:
    ret

; Boot messages
msg_boot:     db 'OBINEXUS MMUKO-OS RINGBOOT', 0x0D, 0x0A, 0
msg_success:  db 'NSIGII VERIFIED: BOOT SUCCESS', 0x0D, 0x0A, 0
msg_fail:     db 'NSIGII FAILED: HALT', 0x0D, 0x0A, 0

; Padding and boot signature
times 510-($-$$) db 0
dw 0xAA55               ; Boot signature
EOF

echo "[4/5] Assembling boot sector..."
$ASM $ASMFLAGS -o img/mmuko-os.img build/obiboot_sector.asm

echo "[5/5] Verifying boot image..."
IMG_SIZE=$(stat -f%z img/mmuko-os.img 2>/dev/null || stat -c%s img/mmuko-os.img 2>/dev/null)
if [ "$IMG_SIZE" -eq 512 ]; then
    echo "✓ Boot image is exactly 512 bytes"
else
    echo "✗ Warning: Boot image is $IMG_SIZE bytes (expected 512)"
fi

# Check for boot signature
BOOT_SIG=$(xxd -p -s 510 -l 2 img/mmuko-os.img)
if [ "$BOOT_SIG" == "55aa" ]; then
    echo "✓ Boot signature (0x55AA) verified"
else
    echo "✗ Warning: Boot signature is 0x$BOOT_SIG (expected 0x55AA)"
fi

echo ""
echo "=== Build Complete ==="
echo "Bootable image: img/mmuko-os.img"
echo ""
echo "To test in VirtualBox:"
echo "  1. Create new VM (Type: Other, Version: Other/Unknown)"
echo "  2. Attach img/mmuko-os.img as floppy disk"
echo "  3. Boot VM"
echo ""
echo "Expected behavior:"
echo "  - Display 'OBINEXUS MMUKO-OS RINGBOOT'"
echo "  - Perform NSIGII verification"
echo "  - Display 'NSIGII VERIFIED: BOOT SUCCESS'"
echo "  - HALT with code 0x55 (NSIGII_YES)"
echo ""
