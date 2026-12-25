#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    printf("\e[94mHello from userspace!\e[0m\n");
    printf("Opening hello.txt...\n");

    int fd = open("hello.txt", O_RDONLY);
    if (fd < 0) {
        printf("Could not open file with error: %d", fd);
    }

    char buffer[256];
    read(fd, buffer, 256);
    printf("\"hello.txt\" buffer: %s\n", buffer);
    printf("argc: %d\n", argc);
    for (int i = 0; i < argc; i++) {
        printf("argv[%d]: %s\n", i, argv[i]);
    }
    return 0;
}