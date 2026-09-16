// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include <seanerbus/c/connection.h>
#include <seanerbus/c/message.h>
#include <seanerbus/c/status.h>
#include <seanerbus/c/types.h>

/**
 * Definitions of the opaque C handles declared in the public headers.
 *
 * Only src/c/\*.cpp translation units may see the definitions; C consumers only ever see incomplete
 * pointers.
 */
struct seanerbus_address
{
    seanerbus::msg::Address inner;
};

/**
 * @see seanerbus_address
 */
struct seanerbus_message
{
    seanerbus::msg::Message inner;
};

/**
 * @see seanerbus_address
 */
struct seanerbus_error
{
    seanerbus::Error inner;
};

/**
 * @see seanerbus_address
 */
struct seanerbus_connection
{
    seanerbus_connection(const std::string& pub_sub_endpoint, const std::string& req_res_endpoint)
    : inner(pub_sub_endpoint, req_res_endpoint)
    {
    }

    seanerbus::client::Connection inner;
};

namespace seanerbus::c
{
/**
 * Allocates an owned seanerbus_error_t from an error message and writes it to *out_error, if
 * out_error is non-NULL. Never throws; if constructing the error handle fails, *out_error is
 * left as NULL rather than propagating a further exception.
 *
 * @param out_error Receives the newly allocated error, or NULL if the caller does not want one.
 * @param message The error description to wrap and hand ownership of to the caller.
 */
inline void assign_error(seanerbus_error_t** out_error, const char* message) noexcept
{
    if (out_error == nullptr)
    {
        return;
    }
    try
    {
        auto error_handle =
            std::make_unique<seanerbus_error_t>(seanerbus_error_t{ seanerbus::Error(message) });
        *out_error = error_handle.release();
    }
    catch (const std::exception&)
    {
        *out_error = nullptr;
    }
}

/**
 * Central exception-translation boundary. Every exported seanerbus_* function body should be
 * wrapped in this guard so that no C++ exception ever crosses the extern "C" boundary.
 *
 * This guard translates C++ exceptions into SEANERBUS_STATUS_EXCEPTION.
 *
 * @param out_error Receives a newly allocated error on failure. May be NULL.
 * @param fn Callable with signature void() that performs the real work and throws on failure.
 * @return SEANERBUS_STATUS_OK on success, or a translated failure status.
 */
template <class Fn>
seanerbus_status_t guard(seanerbus_error_t** out_error, Fn&& fn) noexcept
{
    try
    {
        std::forward<Fn>(fn)();
        return SEANERBUS_STATUS_OK;
    }
    catch (const std::exception& e)
    {
        assign_error(out_error, e.what());
        return SEANERBUS_STATUS_EXCEPTION;
    }
}

/**
 * Delivers a C++ exception to a callback using the C ABI status/error contract.
 *
 * The callback receives a borrowed error handle, valid only for the callback invocation. If
 * constructing the error handle fails, the callback receives an exception status without detail.
 */
template <class Callback>
void invoke_exception_callback(Callback&& callback, const char* message) noexcept
{
    std::optional<seanerbus_error_t> error;
    try
    {
        error.emplace(seanerbus_error_t{ seanerbus::Error(message) });
    }
    catch (const std::exception&)
    {
        std::forward<Callback>(callback)(SEANERBUS_STATUS_EXCEPTION, nullptr);
        return;
    }

    std::forward<Callback>(callback)(SEANERBUS_STATUS_EXCEPTION, &error.value());
}
} // namespace seanerbus::c
