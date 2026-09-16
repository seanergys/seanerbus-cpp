// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/c/connection.h>

#include <memory>
#include <optional>
#include <string>

#include "internal.hpp"
#include "seanerbus/c/status.h"

namespace
{
void invoke_completion_callback(seanerbus_connection_t* connection,
                                seanerbus_completion_callback_t callback, void* user_data,
                                const seanerbus::Expected<void, seanerbus::Error>& result)
{
    if (result.ok())
    {
        callback(connection, SEANERBUS_STATUS_OK, nullptr, user_data);
        return;
    }

    std::optional<seanerbus_error_t> error;
    try
    {
        error.emplace(seanerbus_error_t{ result.get_error() });
    }
    catch (const std::exception& e)
    {
        seanerbus::c::invoke_exception_callback(
            [connection, callback, user_data](seanerbus_status_t status,
                                              const seanerbus_error_t* error) {
                callback(connection, status, error, user_data);
            },
            e.what());
        return;
    }
    callback(connection, SEANERBUS_STATUS_BACKEND_ERROR, &error.value(), user_data);
}

void invoke_message_callback(
    seanerbus_connection_t* connection, seanerbus_message_callback_t callback, void* user_data,
    const seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error>& result)
{
    if (!result.ok())
    {
        std::optional<seanerbus_error_t> error;
        try
        {
            error.emplace(seanerbus_error_t{ result.get_error() });
        }
        catch (const std::exception& e)
        {
            seanerbus::c::invoke_exception_callback(
                [connection, callback, user_data](seanerbus_status_t status,
                                                  const seanerbus_error_t* error) {
                    callback(connection, status, nullptr, error, user_data);
                },
                e.what());
            return;
        }
        callback(connection, SEANERBUS_STATUS_BACKEND_ERROR, nullptr, &error.value(), user_data);
        return;
    }

    std::optional<seanerbus_message_t> message;
    try
    {
        message.emplace(seanerbus_message_t{ result.get_ok() });
    }
    catch (const std::exception& e)
    {
        seanerbus::c::invoke_exception_callback(
            [connection, callback, user_data](seanerbus_status_t status,
                                              const seanerbus_error_t* error) {
                callback(connection, status, nullptr, error, user_data);
            },
            e.what());
        return;
    }
    callback(connection, SEANERBUS_STATUS_OK, &message.value(), nullptr, user_data);
}
} // namespace

seanerbus_status_t seanerbus_connection_create(const char* pub_sub_endpoint,
                                               const char* req_res_endpoint,
                                               seanerbus_connection_t** out_connection,
                                               seanerbus_error_t** out_error)
{
    if (pub_sub_endpoint == nullptr || req_res_endpoint == nullptr || out_connection == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        const std::string pub_sub_endpoint_string{ pub_sub_endpoint };
        const std::string req_res_endpoint_string{ req_res_endpoint };
        auto connection = std::make_unique<seanerbus_connection_t>(pub_sub_endpoint_string,
                                                                   req_res_endpoint_string);
        *out_connection = connection.release();
    });
}

void seanerbus_connection_destroy(seanerbus_connection_t* connection)
{
    const std::unique_ptr<seanerbus_connection_t> owned_connection{ connection };
}

seanerbus_status_t seanerbus_connection_shutdown(seanerbus_connection_t* connection,
                                                 seanerbus_error_t** out_error)
{
    if (connection == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] { connection->inner.shutdown(); });
}

seanerbus_status_t seanerbus_connection_is_shutdown(const seanerbus_connection_t* connection,
                                                    bool* out_is_shutdown,
                                                    seanerbus_error_t** out_error)
{
    if (connection == nullptr || out_is_shutdown == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error,
                               [&] { *out_is_shutdown = connection->inner.is_shutdown(); });
}

seanerbus_status_t seanerbus_connection_get_fd(const seanerbus_connection_t* connection,
                                               int* out_fd, seanerbus_error_t** out_error)
{
    if (connection == nullptr || out_fd == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] { *out_fd = connection->inner.get_fd(); });
}

seanerbus_status_t seanerbus_connection_handle(seanerbus_connection_t* connection,
                                               seanerbus_error_t** out_error)
{
    if (connection == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] { connection->inner.handle(); });
}

seanerbus_status_t seanerbus_connection_publish(seanerbus_connection_t* connection,
                                                const seanerbus_message_t* message,
                                                seanerbus_completion_callback_t callback,
                                                void* user_data, seanerbus_error_t** out_error)
{
    if (connection == nullptr || message == nullptr || callback == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        connection->inner.publish(
            message->inner, [connection, callback,
                             user_data](seanerbus::client::Connection&,
                                        const seanerbus::Expected<void, seanerbus::Error>& result) {
                invoke_completion_callback(connection, callback, user_data, result);
            });
    });
}

seanerbus_status_t seanerbus_connection_subscribe(seanerbus_connection_t* connection,
                                                  const seanerbus_address_t* address,
                                                  seanerbus_message_callback_t callback,
                                                  void* user_data, seanerbus_error_t** out_error)
{
    if (connection == nullptr || address == nullptr || callback == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        connection->inner.subscribe(
            address->inner,
            [connection, callback, user_data](
                seanerbus::client::Connection&,
                const seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error>& result) {
                invoke_message_callback(connection, callback, user_data, result);
            });
    });
}

seanerbus_status_t seanerbus_connection_request(seanerbus_connection_t* connection,
                                                const seanerbus_message_t* message,
                                                seanerbus_message_callback_t callback,
                                                void* user_data, seanerbus_error_t** out_error)
{
    if (connection == nullptr || message == nullptr || callback == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        connection->inner.request(
            message->inner,
            [connection, callback, user_data](
                seanerbus::client::Connection&,
                const seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error>& result) {
                invoke_message_callback(connection, callback, user_data, result);
            });
    });
}

seanerbus_status_t seanerbus_connection_respond_to(seanerbus_connection_t* connection,
                                                   const seanerbus_message_t* request,
                                                   const seanerbus_message_t* response,
                                                   seanerbus_completion_callback_t callback,
                                                   void* user_data, seanerbus_error_t** out_error)
{
    if (connection == nullptr || request == nullptr || response == nullptr || callback == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        connection->inner.respond_to(
            request->inner, response->inner,
            [connection, callback,
             user_data](seanerbus::client::Connection&,
                        const seanerbus::Expected<void, seanerbus::Error>& result) {
                invoke_completion_callback(connection, callback, user_data, result);
            });
    });
}

seanerbus_status_t seanerbus_connection_register_endpoint(seanerbus_connection_t* connection,
                                                          const seanerbus_address_t* address,
                                                          seanerbus_message_callback_t callback,
                                                          void* user_data,
                                                          seanerbus_error_t** out_error)
{
    if (connection == nullptr || address == nullptr || callback == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        connection->inner.register_endpoint(
            address->inner,
            [connection, callback, user_data](
                seanerbus::client::Connection&,
                const seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error>& result) {
                invoke_message_callback(connection, callback, user_data, result);
            });
    });
}
