cmake_minimum_required(VERSION 3.13)

# Verze z VERSION souboru
file(READ "${CMAKE_CURRENT_LIST_DIR}/VERSION" KAPLICKA_VERSION_RAW)
string(STRIP "${KAPLICKA_VERSION_RAW}" KAPLICKA_VERSION)

set(PICO_BOARD_HEADER_DIRS ${CMAKE_CURRENT_LIST_DIR}/boards)
set(PICO_BOARD waveshare_rp2350_relay_6ch CACHE STRING "Board" FORCE)

if(NOT PICO_SDK_PATH)
    set(PICO_SDK_PATH ${CMAKE_CURRENT_SOURCE_DIR}/pico-sdk)
endif()
include(${PICO_SDK_PATH}/pico_sdk_init.cmake)

project(kaplicka VERSION ${KAPLICKA_VERSION} LANGUAGES C CXX ASM)
set(CMAKE_C_STANDARD 11)

if(NOT KAPLICKA_BUILD_DATE)
    string(TIMESTAMP KAPLICKA_BUILD_DATE "%Y-%m-%d" UTC)
endif()
if(NOT KAPLICKA_BUILD_ID)
    string(TIMESTAMP KAPLICKA_BUILD_ID "%Y%m%d" UTC)
endif()

configure_file(
    ${CMAKE_CURRENT_LIST_DIR}/cmake/build_info.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/build_info.h
)

pico_sdk_init()

add_executable(kaplicka
    main.c
    usb_descriptors.c
    src/patterns.c
    src/relay.c
    src/config_store.c
    src/protocol.c
    src/pattern_player.c
    src/scheduler.c
    src/i2s_capture.c
    src/audio_usb.c
    src/debug.c
    src/log.c
    src/rgb_led.c
)

target_include_directories(kaplicka PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}/generated
)

pico_generate_pio_header(kaplicka ${CMAKE_CURRENT_LIST_DIR}/pio/i2s_rx.pio)
pico_generate_pio_header(kaplicka ${CMAKE_CURRENT_LIST_DIR}/pio/ws2812.pio)

target_link_libraries(kaplicka PRIVATE
    pico_stdlib
    hardware_dma
    hardware_pio
    hardware_flash
    hardware_sync
    tinyusb_device
    tinyusb_board
)

target_compile_definitions(kaplicka PRIVATE
    CFG_TUSB_MCU=OPT_MCU_RP2040
    BOARD_TUD_RHPORT=0
    KAPLICKA_VERSION="${KAPLICKA_VERSION}"
    PICO_PIO_USE_GPIO_BASE=1
)

pico_enable_stdio_usb(kaplicka 0)
pico_enable_stdio_uart(kaplicka 0)
pico_add_extra_outputs(kaplicka)
