#!/bin/bash
# ringboot.sh - VirtualBox Ring Boot Test Script
# Creates and boots MMUKO-OS in VirtualBox with NSIGII verification

set -e

VM_NAME="MMUKO-OS-RingBoot"
IMG_PATH="$(pwd)/img/mmuko-os.img"
VM_RAM=64          # 64MB RAM (minimal for boot test)
VM_VRAM=4          # 4MB video RAM

echo "=== MMUKO-OS Ring Boot Test ==="
echo "Setting up VirtualBox VM for NSIGII verification..."

# Check if VirtualBox is installed
if ! command -v VBoxManage &> /dev/null; then
    echo "Error: VirtualBox not found. Please install VirtualBox first."
    exit 1
fi

# Check if boot image exists
if [ ! -f "$IMG_PATH" ]; then
    echo "Error: Boot image not found at $IMG_PATH"
    echo "Please run ./build.sh first"
    exit 1
fi

# Delete existing VM if it exists
if VBoxManage list vms | grep -q "$VM_NAME"; then
    echo "Removing existing VM: $VM_NAME"
    VBoxManage unregistervm "$VM_NAME" --delete 2>/dev/null || true
fi

echo "[1/6] Creating VirtualBox VM..."
VBoxManage createvm --name "$VM_NAME" --ostype "Other" --register

echo "[2/6] Configuring VM settings..."
VBoxManage modifyvm "$VM_NAME" \
    --memory $VM_RAM \
    --vram $VM_VRAM \
    --boot1 floppy \
    --boot2 none \
    --boot3 none \
    --boot4 none \
    --acpi on \
    --ioapic off \
    --pae off \
    --firmware bios

echo "[3/6] Creating floppy controller..."
VBoxManage storagectl "$VM_NAME" \
    --name "Floppy" \
    --add floppy \
    --controller I82078

echo "[4/6] Attaching boot image as floppy disk..."
VBoxManage storageattach "$VM_NAME" \
    --storagectl "Floppy" \
    --port 0 \
    --device 0 \
    --type fdd \
    --medium "$IMG_PATH"

echo "[5/6] Configuring serial port for NSIGII output..."
VBoxManage modifyvm "$VM_NAME" \
    --uart1 0x3F8 4 \
    --uartmode1 file /tmp/mmuko-os-serial.log

echo "[6/6] Starting VM..."
echo ""
echo "VM Configuration:"
echo "  Name: $VM_NAME"
echo "  RAM: ${VM_RAM}MB"
echo "  Boot Device: Floppy ($IMG_PATH)"
echo "  Serial Log: /tmp/mmuko-os-serial.log"
echo ""
echo "Expected Boot Sequence:"
echo "  1. RIFT header verification"
echo "  2. MUCO boot sequence (North/East -> South/West)"
echo "  3. NSIGII quantum state verification"
echo "  4. HALT with code 0x55 (NSIGII_YES)"
echo ""
echo "Press Enter to start VM, or Ctrl+C to cancel..."
read

# Start VM (headless for automated testing)
VBoxManage startvm "$VM_NAME" --type gui

echo ""
echo "VM started. Monitoring boot sequence..."
echo "The VM should:"
echo "  - Display OBINEXUS boot message"
echo "  - Verify NSIGII state machine"
echo "  - HALT with success code"
echo ""
echo "To view serial output:"
echo "  tail -f /tmp/mmuko-os-serial.log"
echo ""
echo "To check VM status:"
echo "  VBoxManage showvminfo $VM_NAME"
echo ""
echo "To power off VM:"
echo "  VBoxManage controlvm $VM_NAME poweroff"
echo ""

# Wait for VM to boot and halt
sleep 5

echo "Checking boot status..."
VM_STATE=$(VBoxManage showvminfo "$VM_NAME" --machinereadable | grep "VMState=" | cut -d'"' -f2)

echo "VM State: $VM_STATE"

if [ "$VM_STATE" == "running" ]; then
    echo "✓ VM is running (boot sequence in progress)"
    echo ""
    echo "NSIGII Verification Test:"
    echo "  - VM should display boot messages"
    echo "  - VM should halt with code 0x55 (85 decimal)"
    echo "  - Monitor VM window to verify boot success"
elif [ "$VM_STATE" == "powered off" ]; then
    echo "✓ VM has halted (boot sequence complete)"
    echo ""
    echo "Boot sequence finished. Check VM console output for verification."
else
    echo "⚠ Unexpected VM state: $VM_STATE"
fi

echo ""
echo "=== Ring Boot Test Complete ==="
echo ""
echo "To re-run test:"
echo "  ./ringboot.sh"
echo ""
echo "To rebuild boot image:"
echo "  ./build.sh"
echo ""