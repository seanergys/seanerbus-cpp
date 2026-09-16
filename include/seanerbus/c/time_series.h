// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#ifndef SEANERBUS_C_TIME_SERIES_H
#define SEANERBUS_C_TIME_SERIES_H

#include <seanerbus/c/export.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "seanerbus/c/connection.h"
#include "seanerbus/c/status.h"
#include "seanerbus/c/types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * Pre-aggregated time-series values for one interval.
     *
     * This is a plain value type. It contains no dynamically allocated memory and does not need a
     * destroy function.
     */
    typedef struct seanerbus_aggregate
    {
        /** Minimum value in the interval. */
        double minimum;
        /** Maximum value in the interval. */
        double maximum;
        /** Sum of raw metric values in the interval. */
        double sum;
        /** Number of raw metric events in the interval. */
        uint64_t count;
        /** Integral of the metric over the interval. */
        double integral;
        /** Active time reported by the time-series database. */
        uint64_t active_time;
    } seanerbus_aggregate_t;

    /**
     * Opaque time-series history handle.
     *
     * History handles received by a callback are borrowed and valid only for that callback. Use
     * seanerbus_history_clone() to retain a history beyond the callback. Cloned histories are owned
     * by the caller and must be released with seanerbus_history_destroy().
     */
    typedef struct seanerbus_history seanerbus_history_t;

    /**
     * Callback invoked when an asynchronous aggregate query completes.
     *
     * On success, status is SEANERBUS_STATUS_OK, aggregate is non-NULL, and error is NULL. On
     * failure, status is non-OK, aggregate is NULL, and error contains a borrowed detailed error
     * when available. The connection and error pointers are borrowed and valid only for the
     * duration of the callback. user_data is passed through unchanged and may be NULL.
     *
     * @param connection Borrowed connection that completed the operation.
     * @param status Completion status.
     * @param aggregate Aggregate result, or NULL on failure.
     * @param error Borrowed detailed error, or NULL on success or when unavailable.
     * @param user_data Caller-provided context pointer.
     */
    typedef void (*seanerbus_aggregate_callback_t)(seanerbus_connection_t* connection,
                                                   seanerbus_status_t status,
                                                   const seanerbus_aggregate_t* aggregate,
                                                   const seanerbus_error_t* error, void* user_data);

    /**
     * Callback invoked when an asynchronous timeline query completes.
     *
     * On success, status is SEANERBUS_STATUS_OK, history is non-NULL, and error is NULL. On
     * failure, status is non-OK, history is NULL, and error contains a borrowed detailed error
     * when available. The connection, history, and error pointers are borrowed and valid only for
     * the duration of the callback. user_data is passed through unchanged and may be NULL.
     *
     * @param connection Borrowed connection that completed the operation.
     * @param status Completion status.
     * @param history Borrowed timeline result, or NULL on failure.
     * @param error Borrowed detailed error, or NULL on success or when unavailable.
     * @param user_data Caller-provided context pointer.
     */
    typedef void (*seanerbus_history_callback_t)(seanerbus_connection_t* connection,
                                                 seanerbus_status_t status,
                                                 const seanerbus_history_t* history,
                                                 const seanerbus_error_t* error, void* user_data);

    /**
     * Asynchronously publishes one timestamp/value pair to a metric address.
     *
     * A successful return means the operation was accepted for asynchronous processing, not that
     * delivery already succeeded. Final success or backend failure is reported through @p callback.
     *
     * @param connection Connection used to publish the time-series value. Must not be NULL.
     * @param address Metric address to publish to. Must not be NULL.
     * @param timestamp_nanoseconds Timestamp in nanoseconds since the Unix epoch.
     * @param value Metric value to publish.
     * @param callback Completion callback invoked when publishing succeeds or fails. Must not be
     * NULL.
     * @param user_data Caller-owned context passed unchanged to @p callback. May be NULL and must
     * remain valid until @p callback runs.
     * @param out_error Receives a newly allocated error handle on immediate failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on successful
     * submission. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on successful submission, or an error status on immediate
     * failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_publish_time_value(
        seanerbus_connection_t* connection, const seanerbus_address_t* address,
        int64_t timestamp_nanoseconds, double value, seanerbus_completion_callback_t callback,
        void* user_data, seanerbus_error_t** out_error);

    /**
     * Asynchronously retrieves one aggregate over a metric time range.
     *
     * A successful return means the query was accepted; the eventual result is delivered through
     * @p callback.
     *
     * @param connection Connection used for the query. Must not be NULL.
     * @param address Metric address to query. Must not be NULL.
     * @param start Start of the query range in nanoseconds since the Unix epoch.
     * @param end End of the query range in nanoseconds since the Unix epoch.
     * @param callback Completion callback invoked when the query succeeds or fails. Must not be
     * NULL.
     * @param user_data Caller-owned context passed unchanged to @p callback. May be NULL and must
     * remain valid until @p callback runs.
     * @param out_error Receives a newly allocated error handle on immediate failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on successful
     * submission. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on successful submission, or an error status on immediate
     * failure.
     */
    SEANERBUS_C_API seanerbus_status_t
    seanerbus_get_aggregate(seanerbus_connection_t* connection, const seanerbus_address_t* address,
                            uint64_t start, uint64_t end, seanerbus_aggregate_callback_t callback,
                            void* user_data, seanerbus_error_t** out_error);

    /**
     * Asynchronously retrieves a flexible timeline over a metric time range.
     *
     * A successful result can contain either raw values or pre-aggregated values. Use
     * seanerbus_history_is_raw() to select the matching indexed accessor.
     *
     * @param connection Connection used for the query. Must not be NULL.
     * @param address Metric address to query. Must not be NULL.
     * @param start Start of the query range in nanoseconds since the Unix epoch.
     * @param end End of the query range in nanoseconds since the Unix epoch.
     * @param interval_max Maximum interval supplied to the time-series service.
     * @param callback Completion callback invoked when the query succeeds or fails. Must not be
     * NULL.
     * @param user_data Caller-owned context passed unchanged to @p callback. May be NULL and must
     * remain valid until @p callback runs.
     * @param out_error Receives a newly allocated error handle on immediate failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on successful
     * submission. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on successful submission, or an error status on immediate
     * failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_get_timeline(
        seanerbus_connection_t* connection, const seanerbus_address_t* address, uint64_t start,
        uint64_t end, uint64_t interval_max, seanerbus_history_callback_t callback, void* user_data,
        seanerbus_error_t** out_error);

    /**
     * Creates an owned copy of a history.
     *
     * Use this to retain a borrowed history received through a callback. The copied history must be
     * released with seanerbus_history_destroy().
     *
     * @param history History to copy. Must not be NULL.
     * @param out_clone Receives the new owned history. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_history_clone(const seanerbus_history_t* history,
                                                               seanerbus_history_t** out_clone,
                                                               seanerbus_error_t** out_error);

    /**
     * Releases an owned history.
     *
     * Passing NULL is allowed and has no effect. Do not destroy a borrowed history received through
     * a callback unless it was first cloned with seanerbus_history_clone().
     *
     * @param history History to release, or NULL.
     */
    SEANERBUS_C_API void seanerbus_history_destroy(seanerbus_history_t* history);

    /**
     * Reports whether a history contains raw values rather than aggregates.
     *
     * @param history History to inspect. Must not be NULL.
     * @param out_is_raw Receives true for raw values or false for aggregates. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_history_is_raw(const seanerbus_history_t* history,
                                                                bool* out_is_raw,
                                                                seanerbus_error_t** out_error);

    /**
     * Returns the number of timestamped entries in a history.
     *
     * The returned count applies to timestamps and the active value representation equally.
     *
     * @param history History to inspect. Must not be NULL.
     * @param out_count Receives the number of entries. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_history_get_count(
        const seanerbus_history_t* history, size_t* out_count, seanerbus_error_t** out_error);

    /**
     * Returns the timestamp for one history entry.
     *
     * @param history History to inspect. Must not be NULL.
     * @param index Zero-based entry index. Must be less than the value from
     * seanerbus_history_get_count().
     * @param out_timestamp_nanoseconds Receives the timestamp in nanoseconds since the Unix epoch.
     * Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_history_get_timestamp(
        const seanerbus_history_t* history, size_t index, int64_t* out_timestamp_nanoseconds,
        seanerbus_error_t** out_error);

    /**
     * Returns one raw value from a raw history.
     *
     * Call seanerbus_history_is_raw() first. This function returns
     * SEANERBUS_STATUS_INVALID_STATE when the history contains aggregates.
     *
     * @param history Raw history to inspect. Must not be NULL.
     * @param index Zero-based entry index. Must be less than the value from
     * seanerbus_history_get_count().
     * @param out_value Receives the raw metric value. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t
    seanerbus_history_get_raw_value(const seanerbus_history_t* history, size_t index,
                                    double* out_value, seanerbus_error_t** out_error);

    /**
     * Returns one aggregate from an aggregated history.
     *
     * Call seanerbus_history_is_raw() first. This function returns
     * SEANERBUS_STATUS_INVALID_STATE when the history contains raw values.
     *
     * @param history Aggregated history to inspect. Must not be NULL.
     * @param index Zero-based entry index. Must be less than the value from
     * seanerbus_history_get_count().
     * @param out_aggregate Receives the aggregate value. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_history_get_aggregate(
        const seanerbus_history_t* history, size_t index, seanerbus_aggregate_t* out_aggregate,
        seanerbus_error_t** out_error);
#ifdef __cplusplus
}
#endif
#endif // !SEANERBUS_C_TIME_SERIES_H
