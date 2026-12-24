#!/usr/bin/env bash

echo -e "\e[94mCreating required directories\e[0m"

mkdir -p .iso/efi/boot
mkdir -p .iso/limine
mkdir -p .tmp/limine-binary
mkdir -p .initrd/bin
mkdir -p .initrd/dev

echo -e "\e[94mDownloading limine dependencies\e[0m"

curl -L -o .tmp/limine-binary.tar.gz https://github.com/Limine-Bootloader/Limine/releases/latest/download/limine-binary.tar.gz
tar -xvf .tmp/limine-binary.tar.gz -C .tmp

echo -e "\e[94mInstalling limine dependencies\e[0m"

mv .tmp/limine-binary/BOOTX64.EFI .iso/efi/boot/BOOTX64.EFI
mv .tmp/limine-binary/limine-bios-cd.bin .iso/limine/limine-bios-cd.bin
mv .tmp/limine-binary/limine-uefi-cd.bin .iso/limine/limine-uefi-cd.bin
mv .tmp/limine-binary/limine-bios.sys .iso/limine/limine-bios.sys

rm -r .tmp

set -euo pipefail

cleanup() {
    if [[ -n "$MOUNT_DIR" ]]; then
        sudo umount "$MOUNT_DIR" 2>/dev/null || true
        rmdir "$MOUNT_DIR" 2>/dev/null || true
    fi

    if [[ -n "$LOOP" ]]; then
        sudo losetup -d "$LOOP" 2>/dev/null || true
    fi
}

trap cleanup EXIT

echo -e "\e[94mCreating hard drive image\e[0m"

./scripts/mkimg.sh

echo -e "\e[94mScaffolding complete!\e[0m"
