// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include "seanerbus/c/types.h"

#include <memory>
#include <string>

#include <cstring>

#include "internal.hpp"

seanerbus_string_view_t seanerbus_string_view_from_data(const char* data, size_t size)
{
    return { data, size };
}

seanerbus_string_view_t seanerbus_string_view_from_c_string(const char* string)
{
    if (string == nullptr)
    {
        return { nullptr, 0 };
    }

    return seanerbus_string_view_from_data(string, std::strlen(string));
}

seanerbus_byte_view_t seanerbus_byte_view_from_data(const void* data, size_t size)
{
    return { data, size };
}

seanerbus_byte_view_t seanerbus_byte_view_from_c_string(const char* string)
{
    if (string == nullptr)
    {
        return { nullptr, 0 };
    }

    return seanerbus_byte_view_from_data(string, std::strlen(string));
}

seanerbus_status_t seanerbus_address_create(seanerbus_address_t** out_address,
                                            seanerbus_error_t** out_error)
{
    if (out_address == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto address = std::make_unique<seanerbus_address_t>();
        *out_address = address.release();
    });
}

seanerbus_status_t seanerbus_address_create_from_u64(uint64_t upper, uint64_t lower,
                                                     seanerbus_address_t** out_address,
                                                     seanerbus_error_t** out_error)
{
    if (out_address == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto address = std::make_unique<seanerbus_address_t>(
            seanerbus_address_t{ seanerbus::msg::Address(upper, lower) });
        *out_address = address.release();
    });
}

seanerbus_status_t seanerbus_address_create_from_string(const char* address,
                                                        seanerbus_address_t** out_address,
                                                        seanerbus_error_t** out_error)
{
    if (address == nullptr || out_address == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        std::string address_str{ address };
        auto address = std::make_unique<seanerbus_address_t>(
            seanerbus_address_t{ seanerbus::msg::Address(address_str) });
        *out_address = address.release();
    });
}

seanerbus_status_t seanerbus_address_create_locator(seanerbus_address_t** out_address,
                                                    seanerbus_error_t** out_error)
{
    if (out_address == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto address = std::make_unique<seanerbus_address_t>(
            seanerbus_address_t{ seanerbus::msg::Address::locator() });
        *out_address = address.release();
    });
}

void seanerbus_address_destroy(seanerbus_address_t* address)
{
    const std::unique_ptr<seanerbus_address_t> owned_address{ address };
}

seanerbus_status_t seanerbus_address_clone(const seanerbus_address_t* address,
                                           seanerbus_address_t** out_address,
                                           seanerbus_error_t** out_error)
{
    if (address == nullptr || out_address == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }
    return seanerbus::c::guard(out_error, [&] {
        auto clone = std::make_unique<seanerbus_address_t>(seanerbus_address_t{ address->inner });
        *out_address = clone.release();
    });
}

seanerbus_status_t seanerbus_address_get_parts(const seanerbus_address_t* address,
                                               uint64_t* out_upper, uint64_t* out_lower,
                                               seanerbus_error_t** out_error)
{
    if (address == nullptr || out_upper == nullptr || out_lower == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        *out_upper = address->inner.u_.upper;
        *out_lower = address->inner.u_.lower;
    });
}

seanerbus_status_t seanerbus_address_to_string(const seanerbus_address_t* address, char* buffer,
                                               size_t buffer_size, size_t* out_size,
                                               seanerbus_error_t** out_error)
{
    if (address == nullptr || out_size == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto address_str = address->inner.as_string();
        auto address_len = address_str.size() + 1; // +1 for null terminator
        *out_size = address_len;
        if (buffer != nullptr && buffer_size >= address_len)
        {
            std::memcpy(buffer, address_str.c_str(), address_len);
        }
    });
}
