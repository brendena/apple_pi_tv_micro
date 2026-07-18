cmake_minimum_required(VERSION 3.20.0)

set(CUSTOM_MODULES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/modules")

list(APPEND ZEPHYR_EXTRA_MODULES
    "${CUSTOM_MODULES_DIR}/I2C_HID"
    "${CUSTOM_MODULES_DIR}/pio_ir_nec"
)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(app)

add_subdirectory(src)