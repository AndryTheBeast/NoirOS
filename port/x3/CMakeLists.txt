# The X3 itself. Built with: node tools/port.js
cmake_minimum_required(VERSION 3.16)
set(COMPONENTS main)
file(STRINGS ${CMAKE_CURRENT_LIST_DIR}/../../core/base.h PROJECT_VER REGEX "define OS_VERSION")
string(REGEX REPLACE ".*\"(.*)\".*" "\\1" PROJECT_VER "${PROJECT_VER}") # what the image says about itself is what the OS says
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(x3)
