// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/c/time_series.h>

#include <seanerbus/helpers/time_series.hpp>

#include <memory>
#include <optional>
#include <variant>
#include <vector>

#include "internal.hpp"

struct seanerbus_history
{
    explicit seanerbus_history(seanerbus::time_series::History history)
    : timestamps(history.get_time_delta())
    {
        if (history.is_raw())
        {
            values = history.to_raw_values().unwrap_ok();
            return;
        }

        values = history.to_aggr_values().unwrap_ok();
    }

    std::vector<int64_t> timestamps;
    std::variant<std::vector<double>, std::vector<seanerbus::time_series::Aggregate>> values;
};

namespace
{
seanerbus_aggregate_t to_c_aggregate(const seanerbus::time_series::Aggregate& aggregate)
{
    return {
        aggregate.minimum, aggregate.maximum,  aggregate.sum,
        aggregate.count,   aggregate.integral, aggregate.activeTime,
    };
}

template <typename Callback>
void invoke_error_callback(Callback callback, const seanerbus::Error& result_error)
{
    std::optional<seanerbus_error_t> error;
    try
    {
        error.emplace(seanerbus_error_t{ result_error });
    }
    catch (const std::exception& e)
    {
        seanerbus::c::invoke_exception_callback(std::forward<Callback>(callback), e.what());
        return;
    }
    callback(SEANERBUS_STATUS_BACKEND_ERROR, &error.value());
}

void invoke_completion_callback(seanerbus_connection_t* connection,
                                seanerbus_completion_callback_t callback, void* user_data,
                                const seanerbus::Expected<void, seanerbus::Error>& result)
{
    if (result.ok())
    {
        callback(connection, SEANERBUS_STATUS_OK, nullptr, user_data);
        return;
    }

    invoke_error_callback(
        [connection, callback, user_data](seanerbus_status_t status,
                                          const seanerbus_error_t* error) {
            callback(connection, status, error, user_data);
        },
        result.get_error());
}

void invoke_aggregate_callback(
    seanerbus_connection_t* connection, seanerbus_aggregate_callback_t callback, void* user_data,
    const seanerbus::Expected<seanerbus::time_series::Aggregate, seanerbus::Error>& result)
{
    if (result.ok())
    {
        auto aggregate = to_c_aggregate(result.get_ok());
        callback(connection, SEANERBUS_STATUS_OK, &aggregate, nullptr, user_data);
        return;
    }

    invoke_error_callback(
        [connection, callback, user_data](seanerbus_status_t status,
                                          const seanerbus_error_t* error) {
            callback(connection, status, nullptr, error, user_data);
        },
        result.get_error());
}

void invoke_history_callback(
    seanerbus_connection_t* connection, seanerbus_history_callback_t callback, void* user_data,
    seanerbus::Expected<seanerbus::time_series::History, seanerbus::Error> result)
{
    if (!result.ok())
    {
        invoke_error_callback(
            [connection, callback, user_data](seanerbus_status_t status,
                                              const seanerbus_error_t* error) {
                callback(connection, status, nullptr, error, user_data);
            },
            result.get_error());
        return;
    }

    std::optional<seanerbus_history_t> history;
    try
    {
        history.emplace(std::move(result).unwrap_ok());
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
    callback(connection, SEANERBUS_STATUS_OK, &history.value(), nullptr, user_data);
}
} // namespace

seanerbus_status_t seanerbus_publish_time_value(seanerbus_connection_t* connection,
                                                const seanerbus_address_t* address,
                                                int64_t timestamp_nanoseconds, double value,
                                                seanerbus_completion_callback_t callback,
                                                void* user_data, seanerbus_error_t** out_error)
{
    if (connection == nullptr || address == nullptr || callback == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        const auto time_point = seanerbus::time::clock::time_point{
            seanerbus::time::clock::duration{ timestamp_nanoseconds }
        };
        seanerbus::time_series::publish_time_value(
            connection->inner, address->inner, time_point, value,
            [connection, callback,
             user_data](seanerbus::client::Connection&,
                        const seanerbus::Expected<void, seanerbus::Error>& result) {
                invoke_completion_callback(connection, callback, user_data, result);
            });
    });
}

seanerbus_status_t seanerbus_get_aggregate(seanerbus_connection_t* connection,
                                           const seanerbus_address_t* address, uint64_t start,
                                           uint64_t end, seanerbus_aggregate_callback_t callback,
                                           void* user_data, seanerbus_error_t** out_error)
{
    if (connection == nullptr || address == nullptr || callback == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        seanerbus::time_series::get_aggregate(
            connection->inner, address->inner, start, end,
            [connection, callback, user_data](
                seanerbus::client::Connection&,
                const seanerbus::Expected<seanerbus::time_series::Aggregate, seanerbus::Error>&
                    result) {
                invoke_aggregate_callback(connection, callback, user_data, result);
            });
    });
}

seanerbus_status_t seanerbus_get_timeline(seanerbus_connection_t* connection,
                                          const seanerbus_address_t* address, uint64_t start,
                                          uint64_t end, uint64_t interval_max,
                                          seanerbus_history_callback_t callback, void* user_data,
                                          seanerbus_error_t** out_error)
{
    if (connection == nullptr || address == nullptr || callback == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        seanerbus::time_series::get_timeline(
            connection->inner, address->inner, start, end, interval_max,
            [connection, callback, user_data](
                seanerbus::client::Connection&,
                seanerbus::Expected<seanerbus::time_series::History, seanerbus::Error> result) {
                invoke_history_callback(connection, callback, user_data, std::move(result));
            });
    });
}

seanerbus_status_t seanerbus_history_clone(const seanerbus_history_t* history,
                                           seanerbus_history_t** out_clone,
                                           seanerbus_error_t** out_error)
{
    if (history == nullptr || out_clone == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto clone = std::make_unique<seanerbus_history_t>(*history);
        *out_clone = clone.release();
    });
}

void seanerbus_history_destroy(seanerbus_history_t* history)
{
    const std::unique_ptr<seanerbus_history_t> owned_history{ history };
}

seanerbus_status_t seanerbus_history_is_raw(const seanerbus_history_t* history, bool* out_is_raw,
                                            seanerbus_error_t** out_error)
{
    if (history == nullptr || out_is_raw == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        *out_is_raw = std::holds_alternative<std::vector<double>>(history->values);
    });
}

seanerbus_status_t seanerbus_history_get_count(const seanerbus_history_t* history,
                                               size_t* out_count, seanerbus_error_t** out_error)
{
    if (history == nullptr || out_count == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] { *out_count = history->timestamps.size(); });
}

seanerbus_status_t seanerbus_history_get_timestamp(const seanerbus_history_t* history, size_t index,
                                                   int64_t* out_timestamp_nanoseconds,
                                                   seanerbus_error_t** out_error)
{
    if (history == nullptr || out_timestamp_nanoseconds == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    if (index >= history->timestamps.size())
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error,
                               [&] { *out_timestamp_nanoseconds = history->timestamps[index]; });
}

seanerbus_status_t seanerbus_history_get_raw_value(const seanerbus_history_t* history, size_t index,
                                                   double* out_value, seanerbus_error_t** out_error)
{
    if (history == nullptr || out_value == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    if (!std::holds_alternative<std::vector<double>>(history->values))
    {
        return SEANERBUS_STATUS_INVALID_STATE;
    }

    const auto& values = std::get<std::vector<double>>(history->values);
    if (index >= values.size())
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] { *out_value = values[index]; });
}

seanerbus_status_t seanerbus_history_get_aggregate(const seanerbus_history_t* history, size_t index,
                                                   seanerbus_aggregate_t* out_aggregate,
                                                   seanerbus_error_t** out_error)
{
    if (history == nullptr || out_aggregate == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    if (!std::holds_alternative<std::vector<seanerbus::time_series::Aggregate>>(history->values))
    {
        return SEANERBUS_STATUS_INVALID_STATE;
    }

    if (index >= std::get<std::vector<seanerbus::time_series::Aggregate>>(history->values).size())
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        const auto& aggregate =
            std::get<std::vector<seanerbus::time_series::Aggregate>>(history->values)[index];
        *out_aggregate = to_c_aggregate(aggregate);
    });
}
