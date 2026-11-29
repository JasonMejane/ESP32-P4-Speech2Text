# SPDX-License-Identifier: Apache-2.0
idf_component_register(SRCS "src/button.cpp" "src/state_machine.cpp" "src/led_pattern.cpp" "src/word_feed.cpp"
                            "src/recogniser_watch.cpp" "src/stand_in_recogniser.cpp"
                            "src/dictation_controller.cpp"
                       INCLUDE_DIRS "include"
                       REQUIRES keyboard)
