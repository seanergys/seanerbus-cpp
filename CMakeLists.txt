# SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
#
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.11)
project(seanerbus VERSION 0.0.1)

find_package(PkgConfig)
find_package(Python COMPONENTS Interpreter Development)

if(Python_FOUND)
    # Detect the installed nanobind package and import it into CMake
    execute_process(
      COMMAND "${Python_EXECUTABLE}" -m nanobind --cmake_dir
      OUTPUT_STRIP_TRAILING_WHITESPACE OUTPUT_VARIABLE nanobind_ROOT)
    find_package(nanobind CONFIG )
    if(nanobind_FOUND)
        set(BUILD_PYTHON_BINDINGS ON)
    else()
        set(BUILD_PYTHON_BINDINGS OFF)
    endif()
else()
    set(BUILD_PYTHON_BINDINGS OFF)
endif()

set(FMT_INSTALL ON)
add_subdirectory(lib/fmt)

pkg_check_modules(capnp REQUIRED IMPORTED_TARGET capnp)

add_library(seanerbus
    "src/client/connection.cpp" 
    "src/client/simple_event_loop.cpp"
    "src/backend/pub_sub/demobus/connection.cpp"
    "src/backend/req_res/demobus/connection.cpp"
    "src/backend/demobus/message.cpp" 
    "src/backend/demobus/error_payload.cpp"
    "src/backend/helper.cpp"
    "src/helpers/time_series.cpp" 
    "src/helpers/resolve.cpp")
set_target_properties(seanerbus PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(seanerbus  PkgConfig::capnp fmt::fmt-header-only)

make_directory("${CMAKE_CURRENT_BINARY_DIR}/seanerbus/demobus")
make_directory("${CMAKE_CURRENT_BINARY_DIR}/seanerbus/msg")

add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/seanerbus/demobus/demobus.capnp.c++"
    COMMAND capnp compile 
        "-oc++:seanerbus/demobus" 
        --src-prefix="${CMAKE_CURRENT_SOURCE_DIR}/demobus_schemas/"
        "${CMAKE_CURRENT_SOURCE_DIR}/demobus_schemas/demobus.capnp"
    COMMENT "Generating Cap'n'Proto files"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

add_custom_target(generate_capnp DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/seanerbus/demobus/demobus.capnp.c++")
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
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>  

    $<INSTALL_INTERFACE:include/>)

add_library(Seanerbus::seanerbus ALIAS seanerbus)


include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/seanerbus.pc.in" "${CMAKE_CURRENT_BINARY_DIR}/seanerbus.pc"
                 @ONLY)


configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/SeanerbusConfig.cmake.in ${CMAKE_CURRENT_BINARY_DIR}/SeanerbusConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Seanerbus)

install(
    TARGETS seanerbus
    EXPORT SeanerbusTargets
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/seanerbus
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})

install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/seanerbus" # source directory
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        FILES_MATCHING # install only matched files
        PATTERN "*.hpp" # select header files
)

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/seanerbus/msg/msg.capnp.h"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/seanerbus/msg)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/seanerbus/demobus/demobus.capnp.h"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/seanerbus/demobus)

install(EXPORT SeanerbusTargets
    FILE SeanerbusTargets.cmake
    DESTINATION "${CMAKE_INSTALL_DATADIR}/Seanerbus/cmake"
    NAMESPACE Seanerbus::)
install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/SeanerbusConfig.cmake"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/Seanerbus/cmake"
)
install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/seanerbus.pc"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig")

if(BUILD_PYTHON_BINDINGS)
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
    find_package(Catch2 CONFIG)

    if(Catch2_FOUND)
        include(CTest)
        include(Catch)

        add_executable(tests tests/test.cpp)
        add_executable(server_tests tests/server_test.cpp)
        
        target_link_libraries(tests PRIVATE Catch2::Catch2WithMain Seanerbus::seanerbus)
        target_link_libraries(server_tests PRIVATE Catch2::Catch2WithMain Seanerbus::seanerbus)
        catch_discover_tests(tests)
        catch_discover_tests(server_tests)
    endif()
endif()
