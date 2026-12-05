#!/usr/bin/env bash

IMAGE="hda.qcow2"
ROOT_GUID="12345678-1234-6767-0000-123456789ABC"
LOOP=""
MOUNT_DIR=""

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

qemu-img create -f raw "$IMAGE" 256M

sgdisk -o "$IMAGE"
sgdisk -n 1:2048:0 -t 1:8300 "$IMAGE" \
    -u "1:$ROOT_GUID"

printf "\e[93mPARTITION UNIQUE GUID: "
sgdisk -i 1 "$IMAGE" | awk '/Partition unique GUID:/ {print $4}'

echo -e "\e[94mAttaching loop device\e[0m"

LOOP=$(sudo losetup --find --show "$IMAGE")

# Register GPT partitions
sudo partx -a "$LOOP"
sudo udevadm settle

PARTITION="${LOOP}p1"

if [[ ! -b "$PARTITION" ]]; then
    echo "Partition device not found: $PARTITION"
    exit 1
fi

echo -e "\e[94mFormatting ext2 filesystem\e[0m"

sudo mkfs.ext2 -F -b 1024 -I 256 \
    -L protOS_ROOT "$PARTITION"

echo -e "\e[94mMounting ext2 filesystem\e[0m"

MOUNT_DIR=$(mktemp -d)
sudo mount -t ext2 "$PARTITION" "$MOUNT_DIR"

echo -e "\e[94mCreating filesystem contents\e[0m"

echo "meow meow mew purr nyaaa" | sudo tee "$MOUNT_DIR/hello.txt" > /dev/null

sudo mkdir -p "$MOUNT_DIR/dev"
sudo mkdir -p "$MOUNT_DIR/bin"
# ...

sudo umount "$MOUNT_DIR"
rmdir "$MOUNT_DIR"
MOUNT_DIR=""

sudo losetup -d "$LOOP"
LOOP=""

echo -e "\e[94mScaffolding complete!\e[0m"
