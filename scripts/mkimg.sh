IMAGE="hda.qcow2"
ROOT_GUID="12345678-1234-6767-0000-123456789ABC"
LOOP=""
MOUNT_DIR=""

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

# ...

sudo umount "$MOUNT_DIR"
rmdir "$MOUNT_DIR"
MOUNT_DIR=""

sudo losetup -d "$LOOP"
LOOP=""
