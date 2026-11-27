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

echo -e "\e[94mCreating hard drive image\e[0m"

qemu-img create -f raw hda.qcow2 256M
sgdisk -o hda.qcow2
sgdisk -n 1:2048:0 -t 1:ef00 hda.qcow2 -u 1:12345678-1234-4321-8765-123456789abc

printf "\e[93mPARTITION UNIQUE GUID: "
sgdisk -i 1 hda.qcow2 | awk '/Partition unique GUID:/ {print $4}'

echo -e "\e[94mScaffolding complete!\e[0m"