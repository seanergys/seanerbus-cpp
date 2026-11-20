# SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.11)
project(seanerbus VERSION 0.0.1)
include(CMakeDependentOption)
include(FeatureSummary)

find_package(PkgConfig)
find_package(Python COMPONENTS Interpreter Development)

if(Python_FOUND)
  # Detect the installed nanobind package and import it into CMake
  execute_process(
      COMMAND "${Python_EXECUTABLE}" -m nanobind --cmake_dir
      OUTPUT_STRIP_TRAILING_WHITESPACE OUTPUT_VARIABLE nanobind_ROOT)
endif()

find_package(nanobind CONFIG )

set(FMT_INSTALL ON)
add_subdirectory(lib/fmt)

pkg_check_modules(capnp REQUIRED IMPORTED_TARGET capnp)

add_library(seanerbus
    "src/client/connection.cpp"
    "src/client/simple_event_loop.cpp"
    "src/backend/pub_sub/seanerbroker/connection.cpp"
    "src/backend/req_res/seanerbroker/connection.cpp"
 
    "src/backend/seanerbroker/message.cpp"
    "src/backend/seanerbroker/error_payload.cpp"
    "src/backend/helper.cpp"
    "src/helpers/time_series.cpp"
    "src/helpers/resolve.cpp")
set_target_properties(seanerbus PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(seanerbus  PkgConfig::capnp fmt::fmt-header-only)

make_directory("${CMAKE_CURRENT_BINARY_DIR}/seanerbus/seanerbroker")
make_directory("${CMAKE_CURRENT_BINARY_DIR}/seanerbus/msg")

option(REQUIRE_PYTHON "Require building Python Bindings")
add_feature_info(REQUIRE_PYTHON REQUIRE_PYTHON "Require building Python bindings")
cmake_dependent_option(USE_PYTHON "Build Python bindings" ON "${Python_FOUND} AND ${nanobind_FOUND}" OFF)
add_feature_info(USE_PYTHON USE_PYTHON "Build Python bindings")

if(${REQUIRE_PYTHON})
    find_package(Python COMPONENTS Interpreter Development REQUIRED)
    find_package(nanobind CONFIG REQUIRED)
endif()


add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/seanerbus/seanerbroker/seanerbroker.capnp.c++"
    COMMAND capnp compile
        "-oc++:seanerbus/seanerbroker"
        --src-prefix="${CMAKE_CURRENT_SOURCE_DIR}/seanerbroker_schemas/"
        "${CMAKE_CURRENT_SOURCE_DIR}/seanerbroker_schemas/seanerbroker.capnp"
    COMMENT "Generating Cap'n'Proto files"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

add_custom_target(generate_capnp DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/seanerbus/seanerbroker/seanerbroker.capnp.c++")
add_dependencies(seanerbus generate_capnp)

add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/seanerbus/msg/msg.capnp.c++"
    COMMAND capnp compile
        "-oc++:seanerbus/msg"
        --src-prefix="${CMAKE_CURRENT_SOURCE_DIR}/schemas"
        "${CMAKE_CURRENT_SOURCE_DIR}/schemas/msg.capnp"
        COMMENT "Generating Payload Cap'n'Proto files"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

add_custom_target(generate_msg_capnp DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/seanerbus/msg/msg.capnp.c++")
add_dependencies(seanerbus generate_msg_capnp)

target_sources(seanerbus PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/seanerbus/msg/msg.capnp.c++")

target_sources(seanerbus PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/seanerbus/msg/msg.capnp.c++")

target_include_directories(
 seanerbus PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include/>
    $<INSTALL_INTERFACE:include/>)

target_include_directories(
 seanerbus SYSTEM PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>)

add_library(Seanerbus::seanerbus ALIAS seanerbus)

add_library(seanerbus_c
    "src/c/status.cpp"
    "src/c/types.cpp"
    "src/c/message.cpp"
    "src/c/connection.cpp"
    "src/c/resolve.cpp"
    "src/c/time_series.cpp")
target_link_libraries(seanerbus_c PUBLIC Seanerbus::seanerbus)
target_include_directories(
 seanerbus_c PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include/>
    $<INSTALL_INTERFACE:include/>)
add_library(Seanerbus::seanerbus_c ALIAS seanerbus_c)

set_target_properties(seanerbus_c PROPERTIES POSITION_INDEPENDENT_CODE ON)


include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/seanerbus.pc.in" "${CMAKE_CURRENT_BINARY_DIR}/seanerbus.pc"
                 @ONLY)
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/seanerbus-c.pc.in"
               "${CMAKE_CURRENT_BINARY_DIR}/seanerbus-c.pc" @ONLY)


configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/SeanerbusConfig.cmake.in ${CMAKE_CURRENT_BINARY_DIR}/SeanerbusConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Seanerbus)

install(
    TARGETS seanerbus seanerbus_c
    EXPORT SeanerbusTargets
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/seanerbus
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})

install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/seanerbus" # source directory
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        FILES_MATCHING # install only matched files
        PATTERN "*.hpp" # select header files
        PATTERN "*.h"
)

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/seanerbus/msg/msg.capnp.h"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/seanerbus/msg)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/seanerbus/seanerbroker/seanerbroker.capnp.h"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/seanerbus/seanerbroker)

install(EXPORT SeanerbusTargets
    FILE SeanerbusTargets.cmake
    DESTINATION "${CMAKE_INSTALL_DATADIR}/Seanerbus/cmake"
    NAMESPACE Seanerbus::)
install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/SeanerbusConfig.cmake"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/Seanerbus/cmake"
)
install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/seanerbus.pc" "${CMAKE_CURRENT_BINARY_DIR}/seanerbus-c.pc"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig")

if(USE_PYTHON)
  nanobind_add_module(seanerbus_cpp_py_impl src/python/bindings.cpp)
  target_link_libraries(seanerbus_cpp_py_impl PUBLIC Seanerbus::seanerbus)
  install(TARGETS seanerbus_cpp_py_impl LIBRARY DESTINATION seanerbus_cpp_py)
  nanobind_add_stub(
      seanerbus_cpp_py_impl_stub
      MODULE seanerbus_cpp_py_impl
      OUTPUT seanerbus_cpp_py_impl.pyi
      MARKER_FILE py.typed
      PYTHON_PATH $<TARGET_FILE_DIR:seanerbus_cpp_py_impl>
      DEPENDS seanerbus_cpp_py_impl
    )
  install(FILES ${CMAKE_CURRENT_BINARY_DIR}/py.typed ${CMAKE_CURRENT_BINARY_DIR}/seanerbus_cpp_py_impl.pyi DESTINATION "seanerbus_cpp_py")
endif()
if(PROJECT_IS_TOP_LEVEL)
  include(CTest)

  add_executable(c_header_compile_test tests/c/header_compile.c)
  target_include_directories(c_header_compile_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
  set_target_properties(c_header_compile_test PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO)

  add_test(NAME c_header_compile_test COMMAND c_header_compile_test)

  find_package(Catch2 CONFIG)

  if(Catch2_FOUND)
    include(Catch)

    add_executable(tests tests/test.cpp)
    add_executable(server_tests tests/server_test.cpp)
    add_executable(c_status_test tests/c/status_test.cpp)
    add_executable(c_types_test tests/c/types_test.cpp)
    add_executable(c_message_test tests/c/message_test.cpp)
    add_executable(c_connection_test tests/c/connection_test.cpp)
    add_executable(c_resolve_test tests/c/resolve_test.cpp)
    add_executable(c_time_series_test tests/c/time_series_test.cpp)
    add_executable(c_resolve_integration_test tests/c/resolve_integration_test.cpp)

    target_link_libraries(tests PRIVATE Catch2::Catch2WithMain Seanerbus::seanerbus seanerbus_c)
    target_link_libraries(server_tests PRIVATE Catch2::Catch2WithMain Seanerbus::seanerbus)
    target_link_libraries(c_status_test PRIVATE Catch2::Catch2WithMain seanerbus_c)
    target_link_libraries(c_types_test PRIVATE Catch2::Catch2WithMain seanerbus_c)
    target_link_libraries(c_message_test PRIVATE Catch2::Catch2WithMain seanerbus_c)
    target_link_libraries(c_connection_test PRIVATE Catch2::Catch2WithMain seanerbus_c)
    target_link_libraries(c_resolve_test PRIVATE Catch2::Catch2WithMain seanerbus_c)
    target_link_libraries(c_time_series_test PRIVATE Catch2::Catch2WithMain seanerbus_c)
    target_link_libraries(c_resolve_integration_test PRIVATE Catch2::Catch2WithMain seanerbus_c Seanerbus::seanerbus)
    catch_discover_tests(tests)
    catch_discover_tests(server_tests)
    catch_discover_tests(c_status_test)
    catch_discover_tests(c_types_test)
    catch_discover_tests(c_message_test)
    catch_discover_tests(c_connection_test)
    catch_discover_tests(c_resolve_test)
    catch_discover_tests(c_time_series_test)
    catch_discover_tests(c_resolve_integration_test)
  endif()
endif()

feature_summary(WHAT ALL)
