# The X3 itself. Built with: node tools/port.js
cmake_minimum_required(VERSION 3.16)
set(COMPONENTS main)
file(STRINGS ${CMAKE_CURRENT_LIST_DIR}/../../core/base.h PROJECT_VER REGEX "define OS_VERSION")
string(REGEX REPLACE ".*\"(.*)\".*" "\\1" PROJECT_VER "${PROJECT_VER}") # what the image says about itself is what the OS says
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/../../core/base.h) # asked again after a change, or a folder that built an older version keeps its number
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(x3)
