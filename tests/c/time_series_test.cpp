// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>

#include <seanerbus/c/time_series.h>

namespace
{
void completion_callback(seanerbus_connection_t* connection, seanerbus_status_t status,
                         const seanerbus_error_t* error, void* user_data)
{
    (void)connection;
    (void)status;
    (void)error;
    (void)user_data;
}

void aggregate_callback(seanerbus_connection_t* connection, seanerbus_status_t status,
                        const seanerbus_aggregate_t* aggregate, const seanerbus_error_t* error,
                        void* user_data)
{
    (void)connection;
    (void)status;
    (void)aggregate;
    (void)error;
    (void)user_data;
}

void history_callback(seanerbus_connection_t* connection, seanerbus_status_t status,
                      const seanerbus_history_t* history, const seanerbus_error_t* error,
                      void* user_data)
{
    (void)connection;
    (void)status;
    (void)history;
    (void)error;
    (void)user_data;
}
} // namespace

// Catch2's expression decomposition intentionally resembles a chained comparison.
// NOLINTBEGIN(bugprone-chained-comparison)
TEST_CASE("C time-series API validates arguments")
{
    REQUIRE(seanerbus_publish_time_value(nullptr, nullptr, 0, 0.0, nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_get_aggregate(nullptr, nullptr, 0, 0, nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_get_timeline(nullptr, nullptr, 0, 0, 0, nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);

    auto* fake_connection = reinterpret_cast<seanerbus_connection_t*>(1);
    auto* fake_address = reinterpret_cast<seanerbus_address_t*>(1);
    REQUIRE(seanerbus_publish_time_value(fake_connection, fake_address, 0, 0.0, nullptr, nullptr,
                                         nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_get_aggregate(fake_connection, fake_address, 0, 0, nullptr, nullptr,
                                    nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_get_timeline(fake_connection, fake_address, 0, 0, 0, nullptr, nullptr,
                                   nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);

    REQUIRE(seanerbus_history_clone(nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_history_is_raw(nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_history_get_count(nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_history_get_timestamp(nullptr, 0, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_history_get_raw_value(nullptr, 0, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_history_get_aggregate(nullptr, 0, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    seanerbus_history_destroy(nullptr);

    (void)completion_callback;
    (void)aggregate_callback;
    (void)history_callback;
}

// NOLINTEND(bugprone-chained-comparison)
