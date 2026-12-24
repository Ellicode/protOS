#!/bin/bash

LOCAL_OVMF_CODE_PATH=".ovmf/OVMF_CODE.fd"
REMOTE_OVMF_CODE_PATH="/usr/share/edk2/x64/OVMF_CODE.4m.fd"
ALLOCATED_MEMORY=512M

QEMU='\033[0;35m'
OVMF='\033[0;32m'
RST='\033[0m'

if [ -f "$LOCAL_OVMF_CODE_PATH" ]; then
    echo -e "[${OVMF}ovmf${RST}]: OVMF detected."
else
    echo -e "[${OVMF}ovmf${RST}]: OVMF not found."
    read -p "[${OVMF}ovmf${RST}]: Do you wish to move automatically $REMOTE_OVMF_CODE_PATH to the '.ovmf' directory? (y/n): " yn
    case $yn in
        [Yy]* ) mkdir -p .ovmf && cp "$REMOTE_OVMF_CODE_PATH" "$LOCAL_OVMF_CODE_PATH"; 
                echo -e "[${OVMF}ovmf${RST}]: Moved successfully.";;
        * ) echo -e "[${OVMF}ovmf${RST}]: Cancelled."; exit;;
    esac
fi

# Check if the caller passed -nographic or a custom -serial flag
DEFAULT_IO=(-vga std -serial stdio)
for arg in "$@"; do
    if [[ "$arg" == "-nographic" || "$arg" == "--nographic" ]]; then
        DEFAULT_IO=()
        break
    elif [[ "$arg" == "-serial" || "$arg" == "--serial" ]]; then
        DEFAULT_IO=(-vga std)
        break
    fi
done

echo -e "[${QEMU}qemu${RST}]: Launching qemu..."

case $1 in
    iso )   
        shift
        qemu-system-x86_64 \
            -m "$ALLOCATED_MEMORY" \
            -drive if=ide,format=raw,file=hda.qcow2 \
            -cdrom build/protOS.iso \
            -boot d \
            -enable-kvm \
            -cpu host \
            "${DEFAULT_IO[@]}" \
            "$@" ;;
    * )     
        qemu-system-x86_64 \
            -m "$ALLOCATED_MEMORY" \
            -drive if=pflash,format=raw,readonly=on,file="$LOCAL_OVMF_CODE_PATH" \
            -drive if=ide,format=raw,file=fat:rw:.iso \
            -drive if=ide,format=raw,file=hda.qcow2 \
            -enable-kvm \
            -cpu host \
            "${DEFAULT_IO[@]}" \
            "$@" ;;
esac
