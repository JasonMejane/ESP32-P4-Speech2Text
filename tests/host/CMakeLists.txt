# SPDX-License-Identifier: Apache-2.0
# The pure logic's tests, on the PC: cmake -S tests/host -B build/host && cmake --build build/host && ctest --test-dir build/host
cmake_minimum_required(VERSION 3.22)
project(speech2text_host_tests C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(COVERAGE "gcov instrumentation" OFF)
option(SANITIZE "address and undefined behaviour sanitizers" ON)

if(DEFINED ENV{IDF_PATH})
    set(IDF_DEFAULT $ENV{IDF_PATH})
else()
    set(IDF_DEFAULT $ENV{HOME}/esp/esp-idf-v6.1)
endif()
set(UNITY_DIR ${IDF_DEFAULT}/components/unity/unity/src CACHE PATH "Unity's sources (ESP-IDF's copy)")
add_library(unity STATIC ${UNITY_DIR}/unity.c)
target_include_directories(unity PUBLIC ${UNITY_DIR})

set(COMPONENTS ${CMAKE_CURRENT_LIST_DIR}/../../firmware/components)
add_library(keyboard STATIC ${COMPONENTS}/keyboard/src/cms_layout.cpp ${COMPONENTS}/keyboard/src/utf8.cpp
                            ${COMPONENTS}/keyboard/src/text_typer.cpp)
target_include_directories(keyboard PUBLIC ${COMPONENTS}/keyboard/include)
add_library(dictation STATIC ${COMPONENTS}/dictation/src/button.cpp ${COMPONENTS}/dictation/src/state_machine.cpp
                             ${COMPONENTS}/dictation/src/led_pattern.cpp ${COMPONENTS}/dictation/src/word_feed.cpp
                             ${COMPONENTS}/dictation/src/recogniser_watch.cpp
                             ${COMPONENTS}/dictation/src/stand_in_recogniser.cpp
                             ${COMPONENTS}/dictation/src/dictation_controller.cpp)
target_include_directories(dictation PUBLIC ${COMPONENTS}/dictation/include)
target_link_libraries(dictation PUBLIC keyboard)
add_library(microphone STATIC ${COMPONENTS}/microphone/src/mic_samples.cpp ${COMPONENTS}/microphone/src/dc_blocker.cpp
                              ${COMPONENTS}/microphone/src/mic_pipeline.cpp)
target_include_directories(microphone PUBLIC ${COMPONENTS}/microphone/include)
# main's recogniser glue, against the test's fakes of the fork's asr:: and transcript:: functions
set(MAIN ${CMAKE_CURRENT_LIST_DIR}/../../firmware/main)
add_library(asr_glue STATIC ${MAIN}/asr_recogniser.cpp)
target_include_directories(asr_glue PUBLIC ${MAIN}
                           ${CMAKE_CURRENT_LIST_DIR}/../../third_party/esp32-pie-asr/components/asr_service/include)
target_link_libraries(asr_glue PUBLIC dictation)
foreach(lib keyboard dictation microphone asr_glue)
    # as the firmware: no exceptions, no RTTI
    target_compile_options(${lib} PRIVATE -Wall -Wextra -Werror -fno-exceptions -fno-rtti)
    if(COVERAGE)
        target_compile_options(${lib} PRIVATE --coverage -O0)
        target_link_options(${lib} PUBLIC --coverage)
    endif()
    if(SANITIZE)
        target_compile_options(${lib} PUBLIC -fsanitize=address,undefined -fno-sanitize=vptr) # vptr needs RTTI
        target_link_options(${lib} PUBLIC -fsanitize=address,undefined)
    endif()
endforeach()

enable_testing()
foreach(t test_utf8 test_cms_layout test_text_typer test_button test_state_machine test_led_pattern test_word_feed
          test_recogniser_watch test_stand_in_recogniser test_mic_samples test_dc_blocker test_mic_pipeline
          test_asr_recogniser
          test_dictation_controller)
    add_executable(${t} ${t}.cpp)
    target_link_libraries(${t} PRIVATE keyboard dictation microphone asr_glue unity)
    add_test(NAME ${t} COMMAND ${t})
endforeach()

# The table against this PC's own xkb ca(multix), when libxkbcommon is here
find_library(XKBCOMMON xkbcommon)
find_path(XKBCOMMON_INCLUDE xkbcommon/xkbcommon.h)
if(XKBCOMMON AND XKBCOMMON_INCLUDE)
    add_executable(test_cms_xkb test_cms_xkb.cpp)
    target_include_directories(test_cms_xkb PRIVATE ${XKBCOMMON_INCLUDE})
    target_link_libraries(test_cms_xkb PRIVATE keyboard unity ${XKBCOMMON})
    add_test(NAME test_cms_xkb COMMAND test_cms_xkb)
endif()
