# Chip is ESP32-D0WDQ6 (revision v1.0)
# Features: WiFi, BT, Dual Core, 240MHz, VRef calibration in efuse, Coding Scheme None
# Crystal is 40MHz
# Detected flash size: 4MB
# Flash voltage set by a strapping pin to 3.3V

include(boards/mpconfigboard_esp32_common.cmake)

list(APPEND SDKCONFIG_DEFAULTS
    boards/sdkconfig.base
    boards/ESP32_RESERVE_CORE/sdkconfig.board
)

list(APPEND MICROPY_DEF_BOARD
    MICROPY_HW_MCU_NAME="ESP32-UNICORE"
)

set(USER_C_MODULES ${CMAKE_CURRENT_LIST_DIR}/micropython.cmake)
set(MICROPY_FROZEN_MANIFEST ${MICROPY_BOARD_DIR}/manifest.py)
