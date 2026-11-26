add_library(libc
    src/sys/syscall.c

    src/string/memcmp.c
    src/string/memcpy.c
    src/string/memmove.c
    src/string/memset.c
    src/string/strcat.c
    src/string/strchr.c
    src/string/strcmp.c
    src/string/strcpy.c
    src/string/strerror.c
    src/string/strerror_r.c
    src/string/strlen.c
    src/string/strncmp.c
    src/string/strncpy.c
    src/string/strrchr.c
    src/string/strtok.c
    src/string/strtok_r.c

    src/stdlib/atoi.c
    src/stdlib/strtol.c
    src/stdlib/core.c

    src/stdio/vsnprintf.c
    src/stdio/snprintf.c
    src/stdio/printf.c

    src/unistd.c
    src/fcntl.c
)

target_include_directories(libc PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_options(libc PRIVATE
    -m64
    -ffreestanding
    -nostdlib
    -fno-stack-protector
    -fno-builtin
)

add_library(crt0 OBJECT
    crt0.asm
)

target_link_libraries(crt0 PRIVATE proto)