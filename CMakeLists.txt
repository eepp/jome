# Copyright (C) 2019 Philippe Proulx <eepp.ca>
#
# This software may be modified and distributed under the terms
# of the MIT license. See the LICENSE file for details.

cmake_minimum_required (VERSION 3.24.0...4.0 FATAL_ERROR)

# project and version
project (jome VERSION 1.5.0)

# default build type
if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set (CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif ()

# standard installation directories
include (GNUInstallDirs)

# configure compiler globally for C++17
set (CMAKE_CXX_EXTENSIONS OFF)
set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)

# jome
add_subdirectory (assets)
add_subdirectory (man)
add_subdirectory (jome)
add_subdirectory (jome-ctl)
