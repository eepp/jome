# Copyright (C) 2019 Philippe Proulx <eepp.ca>
#
# This software may be modified and distributed under the terms
# of the MIT license. See the LICENSE file for details.

# Qt 6
set (CMAKE_AUTOMOC ON)
find_package (Qt6 REQUIRED COMPONENTS Core Network)

# jome-ctl program
add_executable (
    jome-ctl
    jome-ctl.cpp
    q-ctl-client.cpp
)
target_link_libraries (
    jome-ctl
    Qt6::Core
    Qt6::Network
)
target_compile_definitions (
    jome-ctl PRIVATE
    "JOME_VERSION=\"${PROJECT_VERSION}\""
)
target_compile_options (
    jome-ctl PRIVATE
    -Wall -Wextra
)
install (
    TARGETS jome-ctl
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
