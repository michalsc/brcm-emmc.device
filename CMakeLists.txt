cmake_minimum_required(VERSION 3.14.0)
project(brcm-emmc VERSION 2.1.0)

include(cmake/bin2h.cmake)
include(cmake/verstring.cmake)
get_verstring(VERSTRING)

if(NOT TARGET mailbox)
    add_subdirectory(mailbox.resource EXCLUDE_FROM_ALL)
endif()

if(NOT TARGET gic400)
    add_subdirectory(gic400.library EXCLUDE_FROM_ALL)
endif()

add_executable(brcm-emmc.device
    src/main.c
    src/init.c
    src/abortio.c
    src/beginio.c
    src/close.c
    src/expunge.c
    src/extfunc.c
    src/open.c
    src/findtoken.c
    src/mbox.c
    src/emmc.c
    src/unittask.c
    src/io.c
    src/debug.c
    src/partitions.c
)

set_source_files_properties(src/abortio.c PROPERTIES COMPILE_FLAGS 
    "-fcall-saved-d1 -fcall-saved-a0 -fcall-saved-a1")
set_source_files_properties(src/beginio.c PROPERTIES COMPILE_FLAGS 
    "-fcall-saved-d1 -fcall-saved-a0 -fcall-saved-a1")

target_compile_options(brcm-emmc.device PRIVATE -Os -m68040 -mregparm=4 -fomit-frame-pointer)
target_compile_definitions(brcm-emmc.device PRIVATE 
    VERSION_STRING="${VERSTRING}"
    EMMC_VERSION=${CMAKE_PROJECT_VERSION_MAJOR}
    EMMC_REVISION=${CMAKE_PROJECT_VERSION_MINOR})
target_include_directories(brcm-emmc.device PRIVATE include)
target_link_options(brcm-emmc.device PRIVATE -ffreestanding -nostdlib -nostartfiles -s -Wl,-e_rom_start -Wl,-T${CMAKE_CURRENT_SOURCE_DIR}/ldscript.lds)
target_link_libraries(brcm-emmc.device devicetree gic400 mailbox)

set_target_properties(brcm-emmc.device PROPERTIES LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/ldscript.lds)

install(FILES ${CMAKE_BINARY_DIR}/brcm-emmc.device DESTINATION modules/)
