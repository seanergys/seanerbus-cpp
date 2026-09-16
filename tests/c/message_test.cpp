// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <cstring>

#include <seanerbus/c/message.h>
#include <seanerbus/c/types.h>

// Catch2's expression decomposition intentionally resembles a chained comparison.
// NOLINTBEGIN(bugprone-chained-comparison)
TEST_CASE("C message API creates, copies, and inspects messages")
{
    char payload_type_buffer[sizeof("TimeValueV1")] = { 0 };
    char short_buffer[sizeof("TimeValueV1") - 1];
    char user_type_buffer[64] = { 0 };
    char unknown_type_buffer[64] = { 0 };
    unsigned char payload_data[] = { 1, 2, 3 };
    std::uint64_t matching_id = 0;
    std::uint64_t payload_type = 0;
    std::uint64_t upper = 0;
    std::uint64_t lower = 0;
    size_t string_size = 0;
    bool is_user_defined = false;
    seanerbus_address_t* address = nullptr;
    seanerbus_address_t* message_address = nullptr;
    seanerbus_message_t* message = nullptr;
    seanerbus_message_t* clone = nullptr;
    seanerbus_message_t* empty_message = nullptr;
    seanerbus_message_t* user_message = nullptr;
    seanerbus_message_t* unknown_message = nullptr;
    seanerbus_byte_view_t payload =
        seanerbus_byte_view_from_data(payload_data, sizeof(payload_data));
    seanerbus_byte_view_t payload_view = seanerbus_byte_view_from_data(nullptr, 0);

    REQUIRE(seanerbus_address_create_from_u64(10, 20, &address, nullptr) == SEANERBUS_STATUS_OK);

    REQUIRE(seanerbus_message_create(nullptr, SEANERBUS_PAYLOAD_TIME_VALUE_V1, payload, 42,
                                     &message, nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_create(address, SEANERBUS_PAYLOAD_TIME_VALUE_V1, payload, 42, nullptr,
                                     nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    payload = seanerbus_byte_view_from_data(nullptr, sizeof(payload_data));
    REQUIRE(seanerbus_message_create(address, SEANERBUS_PAYLOAD_TIME_VALUE_V1, payload, 42,
                                     &message, nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    payload = seanerbus_byte_view_from_data(payload_data, sizeof(payload_data));

    REQUIRE(seanerbus_message_create(address, SEANERBUS_PAYLOAD_TIME_VALUE_V1, payload, 42,
                                     &message, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(message != nullptr);

    REQUIRE(seanerbus_message_get_matching_id(nullptr, &matching_id, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_matching_id(message, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_matching_id(message, &matching_id, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(matching_id == 42);

    REQUIRE(seanerbus_message_get_address(nullptr, &message_address, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_address(message, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_address(message, &message_address, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_address_get_parts(message_address, &upper, &lower, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(upper == 10);
    REQUIRE(lower == 20);

    REQUIRE(seanerbus_message_is_user_defined_payload(nullptr, &is_user_defined, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_is_user_defined_payload(message, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_is_user_defined_payload(message, &is_user_defined, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(!is_user_defined);

    REQUIRE(seanerbus_message_get_payload_type(nullptr, &payload_type, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_payload_type(message, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_payload_type(message, &payload_type, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(payload_type == SEANERBUS_PAYLOAD_TIME_VALUE_V1);

    REQUIRE(seanerbus_message_get_payload_type_as_string(
                nullptr, nullptr, 0, &string_size, nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_payload_type_as_string(message, nullptr, 0, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_payload_type_as_string(message, nullptr, 0, &string_size,
                                                         nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(string_size == sizeof(payload_type_buffer));
    memset(short_buffer, 'x', sizeof(short_buffer));
    REQUIRE(seanerbus_message_get_payload_type_as_string(message, short_buffer,
                                                         sizeof(short_buffer), &string_size,
                                                         nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(short_buffer[0] == 'x');
    REQUIRE(seanerbus_message_get_payload_type_as_string(message, payload_type_buffer,
                                                         sizeof(payload_type_buffer), &string_size,
                                                         nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(std::strcmp(payload_type_buffer, "TimeValueV1") == 0);

    REQUIRE(seanerbus_message_get_payload(nullptr, &payload_view, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_payload(message, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_payload(message, &payload_view, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(payload_view.size == sizeof(payload_data));
    REQUIRE(std::memcmp(payload_view.data, payload_data, sizeof(payload_data)) == 0);
    payload_data[0] = 99;
    REQUIRE(std::memcmp(payload_view.data, "\x01\x02\x03", payload_view.size) == 0);

    REQUIRE(seanerbus_message_clone(nullptr, &clone, nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_clone(message, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_clone(message, &clone, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(clone != nullptr);
    REQUIRE(clone != message);
    REQUIRE(seanerbus_message_get_payload(clone, &payload_view, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(std::memcmp(payload_view.data, "\x01\x02\x03", payload_view.size) == 0);

    payload = seanerbus_byte_view_from_data(nullptr, 0);
    REQUIRE(seanerbus_message_create(address, SEANERBUS_PAYLOAD_FLUX_LIFECYCLE_HEARTBEAT_V1,
                                     payload, 0, &empty_message, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_message_get_payload(empty_message, &payload_view, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(payload_view.size == 0);

    REQUIRE(seanerbus_message_create(address, UINT64_C(1) << 63, payload, 1, &user_message,
                                     nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_message_is_user_defined_payload(user_message, &is_user_defined, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(is_user_defined);
    REQUIRE(seanerbus_message_get_payload_type_as_string(user_message, user_type_buffer,
                                                         sizeof(user_type_buffer), &string_size,
                                                         nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(std::strcmp(user_type_buffer, "user-defined payload (9223372036854775808)") == 0);

    REQUIRE(seanerbus_message_create(address, 1234, payload, 1, &unknown_message, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_message_get_payload_type_as_string(unknown_message, unknown_type_buffer,
                                                         sizeof(unknown_type_buffer), &string_size,
                                                         nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(std::strcmp(unknown_type_buffer, "Unknown payload type (1234)") == 0);

    seanerbus_message_destroy(nullptr);
    seanerbus_message_destroy(unknown_message);
    seanerbus_message_destroy(user_message);
    seanerbus_message_destroy(empty_message);
    seanerbus_message_destroy(clone);
    seanerbus_message_destroy(message);
    seanerbus_address_destroy(message_address);
    seanerbus_address_destroy(address);
}

// NOLINTEND(bugprone-chained-comparison)
