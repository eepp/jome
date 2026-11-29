# Copyright (C) 2019 Philippe Proulx <eepp.ca>
#
# This software may be modified and distributed under the terms
# of the MIT license. See the LICENSE file for details.

# Qt 6
set (CMAKE_AUTOMOC ON)
find_package (Qt6 REQUIRED COMPONENTS Core Gui Widgets Network)

# JSON for Modern C++
include (FetchContent)
FetchContent_Declare (
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
    FIND_PACKAGE_ARGS
)
FetchContent_MakeAvailable (nlohmann_json)

# {fmt}
set (FMT_INSTALL OFF)
FetchContent_Declare (
    fmt
    URL https://github.com/fmtlib/fmt/releases/download/12.2.1/fmt-12.2.1.zip
    URL_HASH SHA256=870a49acec5bcdab236aeea834ebd7f0b8548a7d8cea33c996b6873a37f2d50c
    FIND_PACKAGE_ARGS 8
)
FetchContent_MakeAvailable (fmt)

# jome program
add_executable (
    jome
    jome.cpp
    q-jome-window.cpp
    q-cat-list-widget-item.cpp
    q-emoji-graphics-item.cpp
    q-emoji-grid-widget.cpp
    q-jome-server.cpp
    emoji-images.cpp
    emoji-db.cpp
    settings.cpp
    emojipedia.cpp
)
target_link_libraries (
    jome
    Qt6::Core
    Qt6::Widgets
    Qt6::Gui
    Qt6::Network
    nlohmann_json::nlohmann_json
    fmt::fmt
)
target_compile_definitions (
    jome PRIVATE
    "JOME_VERSION=\"${PROJECT_VERSION}\""
    "JOME_DATA_DIR=\"${CMAKE_INSTALL_FULL_DATADIR}/jome/data\""
)
target_compile_options (
    jome PRIVATE
    -Wall -Wextra
)
install (
    TARGETS jome
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
