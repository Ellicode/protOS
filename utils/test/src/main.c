#include <stdint.h>
#include <sys/syscall.h>

int main() {
    char *msg = "Haii";

    syscall(512, (uint64_t)msg, 0, 0, 0, 0, 0);
}