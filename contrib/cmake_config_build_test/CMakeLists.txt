# SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.11)
project(seanerbus_examples VERSION 0.0.1)

find_package(Seanerbus REQUIRED)

add_executable(subscribe_test ../../examples/src/subscribe_test.cpp)
add_executable(c_address_example ../../examples/c/address_example.c)

target_link_libraries(subscribe_test PUBLIC Seanerbus::seanerbus)
target_link_libraries(c_address_example PRIVATE Seanerbus::seanerbus_c)

set_target_properties(c_address_example PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO)
