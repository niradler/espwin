cmake_minimum_required(VERSION 3.16)

set(PROJECT_NAME "hello_world_app")

set(EXTRA_COMPONENT_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/../../components/espwin_api
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(${PROJECT_NAME})

