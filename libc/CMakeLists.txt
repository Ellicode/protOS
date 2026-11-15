add_library(libc
    src/string.c
)


target_include_directories(libc PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# set_target_properties(libc PROPERTIES
#     PUBLIC_HEADER "include/proto/proto.h"
# )

target_compile_options(libc PRIVATE
    -m64
    -ffreestanding
    -nostdlib
    -fno-stack-protector
    -fno-builtin
)

add_library(crt0 OBJECT
    crt0.c
)

target_link_libraries(crt0 PRIVATE proto)

target_compile_options(crt0 PRIVATE
    -m64
    -ffreestanding
    -fno-stack-protector
    -fno-builtin
)

target_compile_options(libc PRIVATE
    -m64
    -ffreestanding
    -fno-stack-protector
    -fno-builtin
)