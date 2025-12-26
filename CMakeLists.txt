cmake_minimum_required(VERSION 3.16)

set(PROJECT_NAME "espwin")
set(PROJECT_VER "0.1.0")

set(EXTRA_COMPONENT_DIRS
    components/espwin_init
    components/espwin_bsp
    components/espwin_display
    components/espwin_touch
    components/espwin_sdcard
    components/espwin_wifi
    components/espwin_ble
    components/espwin_api
    components/espwin_app_runtime
    components/espwin_ui
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(${PROJECT_NAME})

