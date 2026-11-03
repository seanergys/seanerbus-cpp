// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>

#include <seanerbus/c/connection.h>
#include <seanerbus/c/status.h>

// Catch2's expression decomposition intentionally resembles a chained comparison.
// NOLINTBEGIN(bugprone-chained-comparison)
TEST_CASE("C connection API validates arguments")
{
    int fd = -1;
    bool is_shutdown = false;
    seanerbus_entity_t* entity = nullptr;
    seanerbus_connection_t* connection = nullptr;
    seanerbus_error_t* error = nullptr;
    seanerbus_message_t* message = nullptr;

    REQUIRE(seanerbus_connection_create(nullptr, "seanerbroker://localhost:5398", &connection,
                                        nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_connection_create("seanerbroker://localhost:5398", nullptr, &connection,
                                        nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_connection_create("seanerbroker://localhost:5398",
                                        "seanerbroker://localhost:5398", nullptr,
                                        nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);

    REQUIRE(seanerbus_connection_create("unsupported://localhost:5398",
                                        "seanerbroker://localhost:5398", &connection,
                                        &error) == SEANERBUS_STATUS_EXCEPTION);
    REQUIRE(connection == nullptr);
    REQUIRE(error != nullptr);
    seanerbus_error_destroy(error);

    REQUIRE(seanerbus_connection_shutdown(nullptr, nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_connection_is_shutdown(nullptr, &is_shutdown, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_connection_is_shutdown(connection, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_connection_get_fd(nullptr, &fd, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_connection_get_fd(connection, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_connection_handle(nullptr, nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_connection_publish(nullptr, message, nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_connection_subscribe(nullptr, entity, nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_connection_request(nullptr, message, nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_connection_respond_to(nullptr, message, message, nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_connection_register_endpoint(nullptr, entity, nullptr, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);

    seanerbus_connection_destroy(nullptr);
}

// NOLINTEND(bugprone-chained-comparison)
