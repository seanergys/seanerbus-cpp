# SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.11)
project(seanerbus_examples VERSION 0.0.1)

add_subdirectory(../ seanerbus)

add_executable(subscribe_test src/subscribe_test.cpp)

target_link_libraries(subscribe_test PUBLIC Seanerbus::seanerbus)

add_executable(publish_test src/publish_test.cpp)

target_link_libraries(publish_test PUBLIC Seanerbus::seanerbus)

add_executable(request_test src/request_test.cpp)

target_link_libraries(request_test PUBLIC Seanerbus::seanerbus)

add_executable(response_test src/response_test.cpp)

target_link_libraries(response_test PUBLIC Seanerbus::seanerbus)

add_executable(c_address_example c/address_example.c)

target_link_libraries(c_address_example PRIVATE Seanerbus::seanerbus_c)

set_target_properties(c_address_example PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO)

add_executable(c_subscribe_example c/subscribe_example.c)

target_link_libraries(c_subscribe_example PRIVATE Seanerbus::seanerbus_c)

set_target_properties(c_subscribe_example PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO)
add_executable(c_publish_example c/publish_example.c)

target_link_libraries(c_publish_example PRIVATE Seanerbus::seanerbus_c)

set_target_properties(c_publish_example PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO)
