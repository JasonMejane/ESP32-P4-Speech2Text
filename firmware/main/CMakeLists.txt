# SPDX-License-Identifier: Apache-2.0
idf_component_register(SRCS "app_main.cpp" "dictation_app.cpp" "esp_journal.cpp" "usb_keyboard.cpp" "status_led.cpp"
                            "i2s_microphone.cpp" "asr_setup.cpp" "asr_recogniser.cpp"
                       PRIV_REQUIRES keyboard dictation microphone asr_service p4sdcard esp_driver_usb_serial_jtag
                                     esp_driver_gpio esp_driver_i2s
                       PRIV_INCLUDE_DIRS ".")
target_compile_options(${COMPONENT_LIB} PRIVATE -fno-exceptions -fno-rtti)
