// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>

#include <cstring>

#include <seanerbus/c/status.h>
#include <seanerbus/c/types.h>

// Catch2's expression decomposition intentionally resembles a chained comparison.
// NOLINTBEGIN(bugprone-chained-comparison)
TEST_CASE("C view helpers create borrowed views")
{
    const char text[] = "hello";
    const unsigned char bytes[] = { 1, 2, 3 };
    const auto partial_string_view = seanerbus_string_view_from_data(text, 3);
    const auto string_view = seanerbus_string_view_from_c_string(text);
    const auto empty_string_view = seanerbus_string_view_from_c_string(nullptr);
    const auto byte_view = seanerbus_byte_view_from_data(bytes, sizeof(bytes));
    const auto string_byte_view = seanerbus_byte_view_from_c_string(text);
    const auto empty_byte_view = seanerbus_byte_view_from_c_string(nullptr);

    REQUIRE(partial_string_view.data == text);
    REQUIRE(partial_string_view.size == 3);
    REQUIRE(string_view.data == text);
    REQUIRE(string_view.size == 5);
    REQUIRE(empty_string_view.data == nullptr);
    REQUIRE(empty_string_view.size == 0);
    REQUIRE(byte_view.data == bytes);
    REQUIRE(byte_view.size == sizeof(bytes));
    REQUIRE(string_byte_view.data == text);
    REQUIRE(string_byte_view.size == 5);
    REQUIRE(empty_byte_view.data == nullptr);
    REQUIRE(empty_byte_view.size == 0);
}

TEST_CASE("C address API creates and formats addresses")
{
    char buffer[37] = { 0 };
    char small_buffer[36];
    uint64_t upper = 0;
    uint64_t lower = 0;
    size_t size = 0;
    seanerbus_address_t* address = nullptr;
    seanerbus_address_t* clone = nullptr;
    seanerbus_address_t* locator = nullptr;
    seanerbus_error_t* error = nullptr;
    seanerbus_error_t* error_clone = nullptr;

    REQUIRE(seanerbus_address_create(nullptr, nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_address_create(&address, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(address != nullptr);
    REQUIRE(seanerbus_address_to_string(address, nullptr, 0, &size, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(size == sizeof(buffer));
    seanerbus_address_destroy(address);

    REQUIRE(seanerbus_address_create_from_u64(0x123456789abcdef0, 0x0123456789abcdef, &address,
                                              nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_address_get_parts(address, &upper, &lower, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(upper == 0x123456789abcdef0);
    REQUIRE(lower == 0x0123456789abcdef);

    std::memset(small_buffer, 'x', sizeof(small_buffer));
    REQUIRE(seanerbus_address_to_string(address, small_buffer, sizeof(small_buffer), &size,
                                        nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(size == sizeof(buffer));
    REQUIRE(small_buffer[0] == 'x');

    REQUIRE(seanerbus_address_to_string(address, buffer, sizeof(buffer), &size, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(std::strcmp(buffer, "12345678-9abc-def0-0123-456789abcdef") == 0);

    REQUIRE(seanerbus_address_clone(address, &clone, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(clone != nullptr);
    REQUIRE(clone != address);
    REQUIRE(seanerbus_address_get_parts(clone, &upper, &lower, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(upper == 0x123456789abcdef0);
    REQUIRE(lower == 0x0123456789abcdef);

    REQUIRE(seanerbus_address_create_from_string("invalid", &address, &error) ==
            SEANERBUS_STATUS_EXCEPTION);
    REQUIRE(error != nullptr);
    REQUIRE(std::strcmp(seanerbus_error_message(error), "invalid UUID string") == 0);
    REQUIRE(seanerbus_error_clone(error, &error_clone) == SEANERBUS_STATUS_OK);
    REQUIRE(error_clone != nullptr);
    REQUIRE(std::strcmp(seanerbus_error_message(error_clone), "invalid UUID string") == 0);
    seanerbus_error_destroy(error_clone);

    REQUIRE(seanerbus_error_clone(nullptr, &error_clone) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(error_clone == nullptr);

    REQUIRE(seanerbus_address_create_locator(&locator, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_address_get_parts(locator, &upper, &lower, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(upper == 0);
    REQUIRE(lower == 0x10ca105);

    seanerbus_error_destroy(error_clone);
    seanerbus_error_destroy(error);
    seanerbus_address_destroy(locator);
    seanerbus_address_destroy(clone);
    seanerbus_address_destroy(address);
}

// NOLINTEND(bugprone-chained-comparison)
