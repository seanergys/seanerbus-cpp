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

seanerbus_status_t seanerbus_entity_create(seanerbus_entity_t** out_entity,
                                           seanerbus_error_t** out_error)
{
    if (out_entity == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto entity = std::make_unique<seanerbus_entity_t>();
        *out_entity = entity.release();
    });
}

seanerbus_status_t seanerbus_entity_create_from_u64(uint64_t upper, uint64_t lower,
                                                    seanerbus_entity_t** out_entity,
                                                    seanerbus_error_t** out_error)
{
    if (out_entity == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto entity = std::make_unique<seanerbus_entity_t>(
            seanerbus_entity_t{ seanerbus::msg::Entity(upper, lower) });
        *out_entity = entity.release();
    });
}

seanerbus_status_t seanerbus_entity_create_from_string(const char* entity,
                                                       seanerbus_entity_t** out_entity,
                                                       seanerbus_error_t** out_error)
{
    if (entity == nullptr || out_entity == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        std::string entity_str{ entity };
        auto entity = std::make_unique<seanerbus_entity_t>(
            seanerbus_entity_t{ seanerbus::msg::Entity(entity_str) });
        *out_entity = entity.release();
    });
}

seanerbus_status_t seanerbus_entity_create_locator(seanerbus_entity_t** out_entity,
                                                   seanerbus_error_t** out_error)
{
    if (out_entity == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto entity = std::make_unique<seanerbus_entity_t>(
            seanerbus_entity_t{ seanerbus::msg::Entity::locator() });
        *out_entity = entity.release();
    });
}

void seanerbus_entity_destroy(seanerbus_entity_t* entity)
{
    const std::unique_ptr<seanerbus_entity_t> owned_entity{ entity };
}

seanerbus_status_t seanerbus_entity_clone(const seanerbus_entity_t* entity,
                                          seanerbus_entity_t** out_entity,
                                          seanerbus_error_t** out_error)
{
    if (entity == nullptr || out_entity == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }
    return seanerbus::c::guard(out_error, [&] {
        auto clone = std::make_unique<seanerbus_entity_t>(seanerbus_entity_t{ entity->inner });
        *out_entity = clone.release();
    });
}

seanerbus_status_t seanerbus_entity_get_parts(const seanerbus_entity_t* entity, uint64_t* out_upper,
                                              uint64_t* out_lower, seanerbus_error_t** out_error)
{
    if (entity == nullptr || out_upper == nullptr || out_lower == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        *out_upper = entity->inner.u_.upper;
        *out_lower = entity->inner.u_.lower;
    });
}

seanerbus_status_t seanerbus_entity_to_string(const seanerbus_entity_t* entity, char* buffer,
                                              size_t buffer_size, size_t* out_size,
                                              seanerbus_error_t** out_error)
{
    if (entity == nullptr || out_size == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto entity_str = entity->inner.as_string();
        auto entity_len = entity_str.size() + 1; // +1 for null terminator
        *out_size = entity_len;
        if (buffer != nullptr && buffer_size >= entity_len)
        {
            std::memcpy(buffer, entity_str.c_str(), entity_len);
        }
    });
}
