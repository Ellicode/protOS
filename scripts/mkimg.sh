#!/bin/bash

set -euo pipefail

IMAGE="hda.qcow2"
ROOT_GUID="12345678-1234-6767-0000-123456789ABC"
LOOP=""
MOUNT_DIR=""
REMOVE_MOUNT_DIR=false

cleanup() {
    local exit_code=$?
    trap - EXIT

    if [[ -n "$MOUNT_DIR" ]]; then
        sudo umount "$MOUNT_DIR" || true
        if [[ "$REMOVE_MOUNT_DIR" == true ]]; then
            rmdir "$MOUNT_DIR" || true
        fi
    fi

    if [[ -n "$LOOP" ]]; then
        sudo losetup -d "$LOOP" || true
    fi

    exit "$exit_code"
}

trap cleanup EXIT

setup_loop() {
    echo -e "\e[94mAttaching loop device\e[0m"

    LOOP=$(sudo losetup --find --show "$IMAGE")
    sudo partx -a "$LOOP"
    sudo udevadm settle

    local partition="${LOOP}p1"
    if [[ ! -b "$partition" ]]; then
        echo "Partition device not found: $partition" >&2
        exit 1
    fi

    PARTITION="$partition"
}

create_image() {
    qemu-img create -f raw "$IMAGE" 256M

    sgdisk -o "$IMAGE"
    sgdisk -n 1:2048:0 -t 1:8300 "$IMAGE" \
        -u "1:$ROOT_GUID"

    printf "\e[93mPARTITION UNIQUE GUID: "
    sgdisk -i 1 "$IMAGE" | awk '/Partition unique GUID:/ {print $4}'

    setup_loop

    echo -e "\e[94mFormatting ext2 filesystem\e[0m"
    sudo mkfs.ext2 -F -b 1024 -I 256 \
        -L protOS_ROOT "$PARTITION"

    echo -e "\e[94mMounting ext2 filesystem\e[0m"
    MOUNT_DIR=$(mktemp -d)
    REMOVE_MOUNT_DIR=true
    sudo mount -t ext2 "$PARTITION" "$MOUNT_DIR"

    echo -e "\e[94mCreating filesystem contents\e[0m"

    echo "meow meow mew purr nyaaa" |
        sudo tee "$MOUNT_DIR/hello.txt" > /dev/null

    sudo mkdir -p "$MOUNT_DIR/bin"
    sudo mkdir -p "$MOUNT_DIR/dev"
    sudo mkdir -p "$MOUNT_DIR/etc"
}


setup_and_mount () {
    mkdir -p "$1"
    setup_loop

    echo -e "\e[94mMounting ext2 filesystem\e[0m"
    sudo mount -t ext2 "$PARTITION" "$1"
    MOUNT_DIR="$1"
}

copy_utilities() {
    local root_dir=".root"
    local -a utilities=()

    while [[ $# -gt 0 ]]; do
        case "$1" in
            --image)
                [[ $# -ge 2 ]] || {
                    echo "Missing value for --image" >&2
                    exit 1
                }
                IMAGE="$2"
                shift 2
                ;;
            --root)
                [[ $# -ge 2 ]] || {
                    echo "Missing value for --root" >&2
                    exit 1
                }
                root_dir="$2"
                shift 2
                ;;
            --)
                shift
                utilities=("$@")
                break
                ;;
            *)
                echo "Unknown copy option: $1" >&2
                exit 1
                ;;
        esac
    done

    if [[ ${#utilities[@]} -eq 0 ]]; then
        echo "No utility binaries supplied" >&2
        exit 1
    fi

    if mountpoint -q "$root_dir"; then
        echo "$root_dir is already mounted" >&2
        exit 1
    fi

    setup_and_mount "$root_dir"

    sudo mkdir -p "$root_dir/bin"
    for utility in "${utilities[@]}"; do
        sudo cp -- "$utility" "$root_dir/bin/"
    done
}

case "${1:-create}" in
    create)
        create_image
        ;;
    copy)
        shift
        copy_utilities "$@"
        ;;
    mount)
        shift
        setup_and_mount "$@"
        ;;
    cleanup)
        cleanup
        ;;
    *)
        echo "Usage: $0 [create|copy ...]" >&2
        exit 1
        ;;
esac
