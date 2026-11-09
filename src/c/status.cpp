// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include "seanerbus/c/status.h"

#include <memory>

#include "internal.hpp"

seanerbus_status_t seanerbus_error_clone(const seanerbus_error_t* error,
                                         seanerbus_error_t** out_error)
{
    if (out_error == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }
    *out_error = nullptr;

    if (error == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(nullptr, [&] {
        auto clone = std::make_unique<seanerbus_error_t>(seanerbus_error_t{ error->inner });
        *out_error = clone.release();
    });
}

seanerbus_status_t seanerbus_error_create(const char* err, int error_code,
                                          seanerbus_error_t** out_error)
{
    return seanerbus::c::guard(nullptr, [&] {
        auto clone = std::make_unique<seanerbus_error_t>(
            seanerbus_error_t{ seanerbus::Error{ err, error_code } });
        *out_error = clone.release();
    });
}

void seanerbus_error_destroy(seanerbus_error_t* error)
{
    const std::unique_ptr<seanerbus_error_t> owned_error{ error };
}

const char* seanerbus_error_message(const seanerbus_error_t* error)
{
    if (error == nullptr)
    {
        return "";
    }

    return error->inner.what();
}

int32_t seanerbus_error_code(const seanerbus_error_t* error)
{
    if (error == nullptr)
    {
        return -1;
    }

    return error->inner.get_error_code();
}
