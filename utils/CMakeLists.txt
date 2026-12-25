add_subdirectory(test)

function(collect_utility_targets directory)
    get_property(subdirectories DIRECTORY "${directory}" PROPERTY SUBDIRECTORIES)
    foreach(subdirectory IN LISTS subdirectories)
        collect_utility_targets("${subdirectory}")
    endforeach()

    get_property(targets DIRECTORY "${directory}" PROPERTY BUILDSYSTEM_TARGETS)
    foreach(target IN LISTS targets)
        get_target_property(target_type "${target}" TYPE)
        if(target_type STREQUAL "EXECUTABLE")
            set_property(GLOBAL APPEND PROPERTY PROTOS_UTILITY_TARGETS "${target}")
        endif()
    endforeach()
endfunction()

set_property(GLOBAL PROPERTY PROTOS_UTILITY_TARGETS)
collect_utility_targets("${CMAKE_CURRENT_SOURCE_DIR}")
get_property(utility_targets GLOBAL PROPERTY PROTOS_UTILITY_TARGETS)

if(NOT utility_targets)
    message(FATAL_ERROR "No utility executable targets found")
endif()

set(copy_utilities_command
    "${CMAKE_SOURCE_DIR}/scripts/mkimg.sh"
    copy
    --image "${CMAKE_SOURCE_DIR}/hda.qcow2"
    --root "${CMAKE_SOURCE_DIR}/.root"
    --
)

foreach(utility_target IN LISTS utility_targets)
    list(APPEND copy_utilities_command "$<TARGET_FILE:${utility_target}>")
endforeach()

add_custom_target(copy-utilities ALL
    COMMAND ${copy_utilities_command}
    DEPENDS ${utility_targets}
    COMMENT "Copying utility binaries to the root filesystem. You will be prompted for your password to mount the root filesystem to \".root\"."
    VERBATIM
)