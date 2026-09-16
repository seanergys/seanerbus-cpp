// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include "seanerbus/c/message.h"

#include <memory>
#include <vector>

#include <cstddef>
#include <cstring>

#include "internal.hpp"

seanerbus_status_t seanerbus_message_create(const seanerbus_address_t* address,
                                            uint64_t payload_type, seanerbus_byte_view_t payload,
                                            uint64_t matching_id, seanerbus_message_t** out_message,
                                            seanerbus_error_t** out_error)
{
    if (address == nullptr || out_message == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    if (payload.data == nullptr && payload.size != 0)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        std::vector<std::byte> payload_bytes;
        if (payload.size > 0)
        {
            const auto* payload_data = static_cast<const std::byte*>(payload.data);
            payload_bytes = std::vector<std::byte>(payload_data, payload_data + payload.size);
        }

        auto message = std::make_unique<seanerbus_message_t>(seanerbus_message_t{
            seanerbus::msg::Message(address->inner, payload_type, payload_bytes, matching_id) });
        *out_message = message.release();
    });
}

void seanerbus_message_destroy(seanerbus_message_t* message)
{
    const std::unique_ptr<seanerbus_message_t> owned_message{ message };
}

seanerbus_status_t seanerbus_message_clone(const seanerbus_message_t* message,
                                           seanerbus_message_t** out_message,
                                           seanerbus_error_t** out_error)
{
    if (message == nullptr || out_message == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto clone = std::make_unique<seanerbus_message_t>(seanerbus_message_t{ message->inner });
        *out_message = clone.release();
    });
}

seanerbus_status_t seanerbus_message_get_address(const seanerbus_message_t* message,
                                                 seanerbus_address_t** out_address,
                                                 seanerbus_error_t** out_error)
{
    if (message == nullptr || out_address == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto address =
            std::make_unique<seanerbus_address_t>(seanerbus_address_t{ message->inner.address() });
        *out_address = address.release();
    });
}

seanerbus_status_t seanerbus_message_get_matching_id(const seanerbus_message_t* message,
                                                     uint64_t* out_matching_id,
                                                     seanerbus_error_t** out_error)
{
    if (message == nullptr || out_matching_id == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] { *out_matching_id = message->inner.matching_id(); });
}

seanerbus_status_t seanerbus_message_is_user_defined_payload(const seanerbus_message_t* message,
                                                             bool* out_is_user_defined,
                                                             seanerbus_error_t** out_error)
{
    if (message == nullptr || out_is_user_defined == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error,
                               [&] { *out_is_user_defined = message->inner.is_user_defined(); });
}

seanerbus_status_t seanerbus_message_get_payload_type(const seanerbus_message_t* message,
                                                      uint64_t* out_payload_type,
                                                      seanerbus_error_t** out_error)
{
    if (message == nullptr || out_payload_type == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error,
                               [&] { *out_payload_type = message->inner.payload_type_as_int(); });
}

seanerbus_status_t seanerbus_message_get_payload_type_as_string(const seanerbus_message_t* message,
                                                                char* buffer, size_t buffer_size,
                                                                size_t* out_size,
                                                                seanerbus_error_t** out_error)
{
    if (message == nullptr || out_size == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto payload_type_str = message->inner.payload_type_to_str();
        auto payload_type_str_size = payload_type_str.size() + 1; // +1 for null terminator
        *out_size = payload_type_str_size;

        if (buffer != nullptr && buffer_size >= payload_type_str_size)
        {
            std::memcpy(buffer, payload_type_str.c_str(), payload_type_str_size);
        }
    });
}

seanerbus_status_t seanerbus_message_get_payload(const seanerbus_message_t* message,
                                                 seanerbus_byte_view_t* out_payload,
                                                 seanerbus_error_t** out_error)
{
    if (message == nullptr || out_payload == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        const auto& payload_bytes = message->inner.payload();
        *out_payload = seanerbus_byte_view_from_data(payload_bytes.data(), payload_bytes.size());
    });
}
