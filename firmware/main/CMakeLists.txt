idf_component_register(SRCS "app_main.cpp" "usb_keyboard.cpp"
                       PRIV_REQUIRES keyboard dictation esp_driver_usb_serial_jtag
                       PRIV_INCLUDE_DIRS ".")
target_compile_options(${COMPONENT_LIB} PRIVATE -fno-exceptions -fno-rtti)
