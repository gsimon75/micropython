// MICROPY_HW_(.*)_NAME can be set by mpconfigboard.cmake if a BOARD_VARIANT is specified.

#ifndef MICROPY_HW_BOARD_NAME
#define MICROPY_HW_BOARD_NAME "ESP32 module w/ one core reserved"
#endif

#ifndef MICROPY_HW_MCU_NAME
#define MICROPY_HW_MCU_NAME "ESP32"
#endif

// Overrides of port-level defaults

// reduce micropython heap to leave more memory for the python code itself
#define MICROPY_GC_INITIAL_HEAP_SIZE (24 * 1024)

// core-level stuff
//#define MICROPY_ENABLE_EMERGENCY_EXCEPTION_BUF (0)
//#define MICROPY_WARNINGS                    (0)
// #define MICROPY_PY_THREAD                   (0) // NOTE: can't disable, the GIL needs it, and rtos does preemptive multitasking, so we need the GIL
#define MICROPY_PY_ESPNOW                   (0)
#define MICROPY_PY_OS_DUPTERM_NOTIFY        (0)
#define MICROPY_PY_OS_SYNC                  (0)
#define MICROPY_PY_OS_UNAME                 (0)

// peripherals I won't need from micropython
#define MICROPY_PY_MACHINE_ADC              (0)
#define MICROPY_PY_MACHINE_ADC_BLOCK        (0)
#define MICROPY_PY_MACHINE_BITSTREAM        (0)
#define MICROPY_PY_MACHINE_DHT_READINTO     (0)
#define MICROPY_PY_MACHINE_PULSE            (0)
#define MICROPY_PY_MACHINE_PWM              (0)
//#define MICROPY_PY_MACHINE_I2C              (0)
//#define MICROPY_PY_MACHINE_SOFTI2C          (0)
//#define MICROPY_PY_MACHINE_SPI              (0)
//#define MICROPY_PY_MACHINE_SOFTSPI          (0)
#define MICROPY_PY_MACHINE_DAC              (0)
#define MICROPY_PY_MACHINE_I2S              (0)
#define MICROPY_PY_MACHINE_WDT              (0)
#define MICROPY_HW_RTC_USER_MEM_MAX         0
#define MICROPY_PY_MACHINE_SDCARD           (0)
#define MICROPY_PY_NETWORK_WLAN_CSI         (0)
#define MICROPY_PY_ONEWIRE                  (0)
#define MICROPY_PY_ESP32_PCNT               (0)
#define MICROPY_HW_ENABLE_USBDEV            (0)
#define MICROPY_HW_ESP_USB_SERIAL_JTAG      (0)
#define MICROPY_HW_ENABLE_MDNS_QUERIES      (0)
#define MICROPY_HW_ENABLE_MDNS_RESPONDER    (0)
#define MICROPY_PY_NETWORK_LAN              (0)
#define MICROPY_PY_MACHINE_TOUCHPAD         (0)

// overrides for global things
#define MICROPY_VFS_POSIX                   (0)
#define MICROPY_VFS_ROM                     (0)
// TODO: check a lot of python features

#define MICROPY_PY_BLUETOOTH                (0)

