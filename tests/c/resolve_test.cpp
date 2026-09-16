// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>

#include <seanerbus/c/resolve.h>

namespace
{
void resolve_callback(seanerbus_connection_t* connection, seanerbus_status_t status,
                      const seanerbus_address_t* const* addresses, size_t address_count,
                      const seanerbus_error_t* error, void* user_data)
{
    (void)connection;
    (void)status;
    (void)addresses;
    (void)address_count;
    (void)error;
    (void)user_data;
}

void reverse_resolve_callback(seanerbus_connection_t* connection, seanerbus_status_t status,
                              const seanerbus_name_entry_t* name_entries, size_t name_entry_count,
                              const seanerbus_error_t* error, void* user_data)
{
    (void)connection;
    (void)status;
    (void)name_entries;
    (void)name_entry_count;
    (void)error;
    (void)user_data;
}

void completion_callback(seanerbus_connection_t* connection, seanerbus_status_t status,
                         const seanerbus_error_t* error, void* user_data)
{
    (void)connection;
    (void)status;
    (void)error;
    (void)user_data;
}
} // namespace

// Catch2's expression decomposition intentionally resembles a chained comparison.
// NOLINTBEGIN(bugprone-chained-comparison)
TEST_CASE("C name-entry helpers create borrowed entries")
{
    const char key[] = "name";
    const char value[] = "value";
    const auto key_view = seanerbus_string_view_from_c_string(key);
    const auto value_view = seanerbus_string_view_from_c_string(value);
    const auto entry_from_views = seanerbus_name_entry_from_views(key_view, value_view);
    const auto entry_from_strings = seanerbus_name_entry_from_c_strings(key, value);
    const auto empty_entry = seanerbus_name_entry_from_c_strings(nullptr, nullptr);

    REQUIRE(entry_from_views.key.data == key);
    REQUIRE(entry_from_views.key.size == 4);
    REQUIRE(entry_from_views.value.data == value);
    REQUIRE(entry_from_views.value.size == 5);
    REQUIRE(entry_from_strings.key.data == key);
    REQUIRE(entry_from_strings.key.size == 4);
    REQUIRE(entry_from_strings.value.data == value);
    REQUIRE(entry_from_strings.value.size == 5);
    REQUIRE(empty_entry.key.data == nullptr);
    REQUIRE(empty_entry.key.size == 0);
    REQUIRE(empty_entry.value.data == nullptr);
    REQUIRE(empty_entry.value.size == 0);
}

TEST_CASE("C resolve API validates arguments")
{
    const auto missing_key = seanerbus_name_entry_from_c_strings(nullptr, "value");
    const auto missing_value = seanerbus_name_entry_from_c_strings("key", nullptr);
    auto* fake_connection = reinterpret_cast<seanerbus_connection_t*>(1);
    auto* fake_address = reinterpret_cast<seanerbus_address_t*>(1);

    REQUIRE(seanerbus_resolve(nullptr, nullptr, 0, nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_resolve(fake_connection, nullptr, 1, resolve_callback, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_resolve(fake_connection, &missing_key, 1, resolve_callback, nullptr,
                              nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_resolve(fake_connection, &missing_value, 1, resolve_callback, nullptr,
                              nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);

    REQUIRE(seanerbus_reverse_resolve(nullptr, nullptr, nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_reverse_resolve(fake_connection, nullptr, reverse_resolve_callback, nullptr,
                                      nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_reverse_resolve(fake_connection, fake_address, nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);

    REQUIRE(seanerbus_register_resolve(nullptr, nullptr, 0, nullptr, nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_register_resolve(fake_connection, nullptr, 1, fake_address,
                                       completion_callback, nullptr,
                                       nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_register_resolve(fake_connection, &missing_key, 1, fake_address,
                                       completion_callback, nullptr,
                                       nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_register_resolve(fake_connection, &missing_value, 1, fake_address,
                                       completion_callback, nullptr,
                                       nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);

    REQUIRE(seanerbus_unregister_resolve(nullptr, nullptr, nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_unregister_resolve(fake_connection, nullptr, completion_callback, nullptr,
                                         nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_unregister_resolve(fake_connection, fake_address, nullptr, nullptr,
                                         nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
}

// NOLINTEND(bugprone-chained-comparison)
