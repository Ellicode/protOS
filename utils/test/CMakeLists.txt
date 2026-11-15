add_executable(test
    $<TARGET_OBJECTS:crt0>
    src/main.c
)

target_link_libraries(test PRIVATE libc)

target_compile_options(test PRIVATE
    -ffreestanding
    -fno-stack-protector
    -march=x86-64
)

target_link_options(test PRIVATE
    -nostdlib
    -nostartfiles
    -nodefaultlibs
    -no-pie
    -fno-stack-protector
    -T${CMAKE_SOURCE_DIR}/utils/linker.ld
)

add_custom_command(
    TARGET      test
    POST_BUILD
    COMMAND     ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:test>" "${CMAKE_SOURCE_DIR}/.initrd/bin/test"
    COMMENT     "Copying \"test\" to initrd"
    VERBATIM
)