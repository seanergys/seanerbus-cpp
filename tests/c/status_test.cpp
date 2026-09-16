// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>

#include <cstring>

#include <seanerbus/c/status.h>

// Catch2's expression decomposition intentionally resembles a chained comparison.
// NOLINTBEGIN(bugprone-chained-comparison)
TEST_CASE("C status API validates null handles")
{
    seanerbus_error_t* error = nullptr;

    REQUIRE(seanerbus_error_clone(nullptr, &error) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_error_clone(error, nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(std::strcmp(seanerbus_error_message(nullptr), "") == 0);
    REQUIRE(seanerbus_error_code(nullptr) == -1);

    seanerbus_error_destroy(nullptr);
}

// NOLINTEND(bugprone-chained-comparison)
