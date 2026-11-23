idf_component_register(SRCS "app_main.cpp" "usb_keyboard.cpp" "status_led.cpp"
                       PRIV_REQUIRES keyboard dictation esp_driver_usb_serial_jtag esp_driver_gpio
                       PRIV_INCLUDE_DIRS ".")
target_compile_options(${COMPONENT_LIB} PRIVATE -fno-exceptions -fno-rtti)
