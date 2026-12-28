cmake_minimum_required(VERSION 3.28.0)

set(BOARD "adafruit_itsybitsy/nrf52840")
set(BOARD_FLASH_RUNNER "openocd" CACHE STRING "" FORCE)
set(BOARD_DEBUG_RUNNER "openocd" CACHE STRING "" FORCE)
set(OPENOCD_NRF5_INTERFACE "stlink" CACHE STRING "" FORCE)
set(OPENOCD_NRF5_TRANSPORT "hla_swd" CACHE STRING "" FORCE)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(sense-controller)

target_sources(app
    PRIVATE
        src/accelerometer.c
        src/bluetooth.c
        src/config.c
        src/console.c
		src/digital_filter.c
        src/estimation.c
		src/kalman_filter.c
		src/led.c
		src/main.c
		src/matrix.c
        src/tof.c
)
target_include_directories(app
    PRIVATE
        include/
)

