#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    int fd = open("/mnt/hello.txt", O_RDONLY);
    if (fd < 0) {
        printf("Could not open file with error: %d", fd);
    }
    char buffer[256];
    read(fd, buffer, 256);
    printf("buffer: %s\n", buffer);
    printf("argc: %d\n", argc);
    for (int i = 0; i < argc; i++) {
        printf("argv[%d]: %s\n", i, argv[i]);
    }
    return 0;
}