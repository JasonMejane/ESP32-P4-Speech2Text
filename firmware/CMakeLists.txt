# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.22)
# The recogniser: the fork's engine (pieasr) and service components (asr_service, p4sdcard)
set(FORK ${CMAKE_CURRENT_LIST_DIR}/../third_party/esp32-pie-asr)
set(EXTRA_COMPONENT_DIRS ${FORK}/pieasr ${FORK}/components)
set(COMPONENTS main)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(speech2text)
