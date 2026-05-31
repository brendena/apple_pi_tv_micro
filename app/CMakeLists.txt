cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(app)

#list(APPEND ZEPHYR_EXTRA_MODULES 
#    "${CUSTOM_MODULES_DIR}/I2C_HID
#)

add_subdirectory(src)