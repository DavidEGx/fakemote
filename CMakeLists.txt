cmake_minimum_required(VERSION 3.13)

find_program(STRIPIOS stripios REQUIRED)

set(FAKEMOTE_MAJOR 0)
set(FAKEMOTE_MINOR 5)
set(FAKEMOTE_PATCH 1)
execute_process(COMMAND
    git describe --dirty --always --exclude "*"
    OUTPUT_VARIABLE FAKEMOTE_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

project(
    fakemote
    VERSION ${FAKEMOTE_MAJOR}.${FAKEMOTE_MINOR}.${FAKEMOTE_PATCH}
    LANGUAGES ASM C
)

set(ARCH -mcpu=arm926ej-s -mthumb -mthumb-interwork -mbig-endian)

set(CMAKE_C_STANDARD 11)

add_compile_options(
    ${ARCH}
    -O2
    -g3
    -ffreestanding
    -fomit-frame-pointer
    -ffunction-sections
    -Wall
    -fno-builtin
)

add_executable(fakemote
    source/start.s
    source/main.c
    source/hci_state.c
    source/injmessage.c
    source/input_device.c
    source/button_map.c
    source/fake_wiimote.c
    source/fake_wiimote_mgr.c
    source/libc.c
    source/wiimote_crypto.c
    source/conf.c
)

target_include_directories(fakemote PRIVATE
    include
)

option(ULTIMATE2C_PROFILES "Automatic Ultimate 2C game profiles" OFF)
if(ULTIMATE2C_PROFILES)
    target_sources(fakemote PRIVATE source/profiles.c)
    target_compile_definitions(fakemote PRIVATE ULTIMATE2C_PROFILES)
endif()
option(ULTIMATE2C_SIDEWAYS "Start Ultimate 2C in sideways Remote mode" OFF)
target_compile_definitions(fakemote PRIVATE
    $<$<BOOL:${ULTIMATE2C_SIDEWAYS}>:ULTIMATE2C_SIDEWAYS>
    FAKEMOTE_MAJOR=${FAKEMOTE_MAJOR}
    FAKEMOTE_MINOR=${FAKEMOTE_MINOR}
    FAKEMOTE_PATCH=${FAKEMOTE_PATCH}
    FAKEMOTE_HASH=${FAKEMOTE_HASH}
)

target_link_libraries(fakemote PRIVATE
    cios-lib
    gcc
    embedded-game-controller
)

target_link_options(fakemote PRIVATE
    ${ARCH}
    -nostartfiles
    -nostdlib
    -Wl,-T,${CMAKE_CURRENT_SOURCE_DIR}/link.ld,-Map,${CMAKE_PROJECT_NAME}.map
    -Wl,--gc-sections
    -Wl,-static
)

add_custom_target(app ALL
    DEPENDS ${CMAKE_BINARY_DIR}/FAKEMOTE.app
)

add_custom_command(
    DEPENDS ${CMAKE_PROJECT_NAME}
    OUTPUT ${CMAKE_BINARY_DIR}/FAKEMOTE.app
    COMMAND ${STRIPIOS} ${CMAKE_PROJECT_NAME}.elf ${CMAKE_BINARY_DIR}/FAKEMOTE.app
)

# Use the pinned EGC checkout without modifying its working tree.
set(EGC_STAGE "${CMAKE_CURRENT_BINARY_DIR}/egc-src")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    patches/prepare-egc.sh patches/egc-ultimate2c.patch)
execute_process(COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/patches/prepare-egc.sh" "${EGC_STAGE}"
                RESULT_VARIABLE egc_status)
if(NOT egc_status EQUAL 0)
    message(FATAL_ERROR "Could not prepare Ultimate 2C controller support")
endif()
add_subdirectory("${EGC_STAGE}" embedded-game-controller)
