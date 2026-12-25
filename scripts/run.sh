#!/bin/bash

LOCAL_OVMF_CODE_PATH=".ovmf/OVMF_CODE.fd"
REMOTE_OVMF_CODE_PATH="/usr/share/edk2/x64/OVMF_CODE.4m.fd"
ALLOCATED_MEMORY=256M # Minimum: 115Mb
ROOT_DIR=".root"

if mountpoint -q "$ROOT_DIR"; then
    echo -e "\e[94mUnmounting $ROOT_DIR...\e[0m"
    if ! sudo umount "$ROOT_DIR"; then
        echo -e "\e[91mFailed to unmount $ROOT_DIR.\e[0m" >&2
        exit 1
    fi
fi

if [ -f "$LOCAL_OVMF_CODE_PATH" ]; then
    echo -e "\e[94mOVMF detected.\e[0m"
else
    echo -e "\e[94mOVMF not found.\e[0m"
    read -p "\e[93mDo you wish to move automatically $REMOTE_OVMF_CODE_PATH to the '.ovmf' directory? (y/n): \e[0m" yn
    case $yn in
        [Yy]* ) mkdir -p .ovmf && cp "$REMOTE_OVMF_CODE_PATH" "$LOCAL_OVMF_CODE_PATH"; 
                echo -e "\e[94mMoved successfully.\e[0m";;
        * ) echo -e "\e[94mCancelled.\e[0m"; exit;;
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

echo -e "\e[94mLaunching qemu...\e[0m"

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
