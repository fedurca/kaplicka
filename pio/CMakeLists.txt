cmake_minimum_required(VERSION 3.13)

# Nastaví cestu k SDK, které je ve stejné složce jako tento soubor
set(PICO_SDK_PATH ${CMAKE_CURRENT_SOURCE_DIR}/pico-sdk)

# Načte hlavní konfigurační soubor SDK. MUSÍ být před příkazem project().
include(${PICO_SDK_PATH}/pico_sdk_init.cmake)

project(pico_6mic_soundcard C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Inicializuje knihovny SDK pro projekt
pico_sdk_init()

# 1. Nejprve VYTVOŘÍME programový cíl (target)
add_executable(pico_6mic_soundcard
    main.c
)

# 2. AŽ POTOM můžeme cíl modifikovat dalšími příkazy
pico_generate_pio_header(pico_6mic_soundcard ${CMAKE_CURRENT_LIST_DIR}/pio/i2s_rx.pio)

# 3. Přilinkujeme knihovny
target_link_libraries(pico_6mic_soundcard PRIVATE
    pico_stdlib
    pico_multicore
    hardware_dma
    hardware_pio
    hardware_irq
    tinyusb_device
    tinyusb_board
)

# 4. Povolíme další funkce
# POZNÁMKA: stdio přes USB bylo vypnuto (hodnota 0), aby se nepletlo s TinyUSB audio.
pico_enable_stdio_usb(pico_6mic_soundcard 0)
pico_enable_stdio_uart(pico_6mic_soundcard 1) # Můžete použít UART pro výpisy

pico_add_extra_outputs(pico_6mic_soundcard)

message(STATUS "Build configuration complete.")