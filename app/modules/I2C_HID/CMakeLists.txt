add_subdirectory_ifdef(CONFIG_ZEPHYR_I2C_HID src)


if(NOT CONFIG_I2C_HID_MAX_SIZE_HID_BUFFER GREATER 0)
  message(FATAL_ERROR "CONFIG_I2C_HID_MAX_SIZE_HID_BUFFER must be set in prj.conf")
endif()