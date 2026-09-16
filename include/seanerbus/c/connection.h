// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT
#ifndef SEANERBUS_C_CONNECTION_H
#define SEANERBUS_C_CONNECTION_H

#include <stdbool.h>
#include <stdint.h>

#include "seanerbus/c/export.h"
#include "seanerbus/c/message.h"
#include "seanerbus/c/status.h"
#include "seanerbus/c/types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * Opaque SeanerBUS connection handle.
     *
     * Represents the one combined C++ seanerbus::client::Connection. It owns both the pub/sub and
     * req/res backend connections. Connection objects created by seanerbus_connection_create() are
     * owned by the caller and must be released with seanerbus_connection_destroy() when no longer
     * needed. Connection pointers received through callbacks are borrowed and valid only for the
     * duration of the callback invocation.
     */
    typedef struct seanerbus_connection seanerbus_connection_t;

    /**
     * Callback invoked when an asynchronous operation completes without a message result.
     *
     * On success, status is SEANERBUS_STATUS_OK and error is NULL. On failure, status is non-OK
     * and error contains a borrowed detailed error when available. The connection and error
     * pointers are borrowed and valid only for the duration of the callback. user_data is passed
     * through unchanged and may be NULL.
     *
     * @param connection Borrowed connection that completed the operation.
     * @param status Completion status.
     * @param error Borrowed detailed error, or NULL on success or when unavailable.
     * @param user_data Caller-provided context pointer.
     */
    typedef void (*seanerbus_completion_callback_t)(seanerbus_connection_t* connection,
                                                    seanerbus_status_t status,
                                                    const seanerbus_error_t* error,
                                                    void* user_data);

    /**
     * Callback invoked when an asynchronous operation produces a message result.
     *
     * On success, status is SEANERBUS_STATUS_OK, message is non-NULL, and error is NULL. On
     * failure, status is non-OK, message is NULL, and error contains a borrowed detailed error
     * when available. The connection, message, and error pointers are borrowed and valid only for
     * the duration of the callback. user_data is passed through unchanged and may be NULL.
     *
     * @param connection Borrowed connection that completed the operation.
     * @param status Completion status.
     * @param message Borrowed received message, or NULL on failure.
     * @param error Borrowed detailed error, or NULL on success or when unavailable.
     * @param user_data Caller-provided context pointer.
     */
    typedef void (*seanerbus_message_callback_t)(seanerbus_connection_t* connection,
                                                 seanerbus_status_t status,
                                                 const seanerbus_message_t* message,
                                                 const seanerbus_error_t* error, void* user_data);

    /**
     * Creates an owned connection to the SeanerBUS pub/sub and req/res backends.
     *
     * Endpoint strings are copied. The created connection must be released with
     * seanerbus_connection_destroy().
     *
     * @param pub_sub_endpoint Null-terminated pub/sub backend endpoint. Must not be NULL.
     * @param req_res_endpoint Null-terminated req/res backend endpoint. Must not be NULL.
     * @param out_connection Receives the new owned connection. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_connection_create(
        const char* pub_sub_endpoint, const char* req_res_endpoint,
        seanerbus_connection_t** out_connection, seanerbus_error_t** out_error);

    /**
     * Releases an owned connection.
     *
     * Call seanerbus_connection_shutdown() and ensure that no callback is active before releasing
     * the connection. Passing NULL is allowed and has no effect.
     *
     * @param connection Connection to release, or NULL.
     */
    SEANERBUS_C_API void seanerbus_connection_destroy(seanerbus_connection_t* connection);

    /**
     * Requests a normal shutdown. Pending requests are canceled and their callbacks receive an
     * error result according to the backend behavior.
     *
     * @param connection Connection to shutdown. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_connection_shutdown(
        seanerbus_connection_t* connection, seanerbus_error_t** out_error);

    /**
     * Reports whether shutdown has been requested for the connection.
     *
     * @param connection Connection to inspect. Must not be NULL.
     * @param out_is_shutdown Receives true after shutdown has been requested. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t
    seanerbus_connection_is_shutdown(const seanerbus_connection_t* connection,
                                     bool* out_is_shutdown, seanerbus_error_t** out_error);

    /**
     * Returns the connection's event-loop file descriptor.
     *
     * The caller must watch this descriptor only for readability with an external event loop. When
     * the descriptor is readable, the caller must invoke
     * seanerbus_connection_handle() on the same connection. The descriptor is borrowed: the caller
     * must not close it, and it remains valid only while the connection remains alive.
     *
     * @param connection Connection to inspect. Must not be NULL.
     * @param out_fd Receives the readable file descriptor. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_connection_get_fd(
        const seanerbus_connection_t* connection, int* out_fd, seanerbus_error_t** out_error);

    /**
     * Processes pending SeanerBUS backend activity for the connection.
     *
     * Call this after the file descriptor returned by seanerbus_connection_get_fd() becomes
     * readable. Processing may invoke publish completions, subscription callbacks, request
     * completions, endpoint callbacks, and cancellation callbacks.
     *
     * @param connection Connection with pending event-loop work. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t
    seanerbus_connection_handle(seanerbus_connection_t* connection, seanerbus_error_t** out_error);

    /**
     * Submits a generic message for pub/sub delivery through the combined connection.
     *
     * A successful return means the operation was accepted for asynchronous processing, not that
     * delivery already succeeded. Final success or backend failure is reported through @p callback.
     *
     * @param connection Connection used to publish the message. Must not be NULL.
     * @param message Generic message to publish. Must not be NULL.
     * @param callback Completion callback invoked when publishing succeeds or fails. Must not be
     * NULL.
     * @param user_data Caller-owned context passed unchanged to @p callback. May be NULL; it must
     * remain valid until @p callback runs.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_connection_publish(
        seanerbus_connection_t* connection, const seanerbus_message_t* message,
        seanerbus_completion_callback_t callback, void* user_data, seanerbus_error_t** out_error);

    /**
     * Registers a subscription for messages published to the given address.
     *
     * The subscription becomes active after successful submission and remains registered until the
     * connection shuts down. Each received message is delivered through @p callback.
     *
     * On successful delivery, the callback receives SEANERBUS_STATUS_OK, a borrowed message, and a
     * NULL error. On failure, it receives a non-success status, a NULL message, and a borrowed
     * detailed error when available. @p callback must clone a message or error before retaining it
     * beyond the invocation.
     *
     * @param connection Connection on which to register the subscription. Must not be NULL.
     * @param address Address to receive published messages from. Must not be NULL. It is read
     * during registration.
     * @param callback Repeating callback invoked for received messages or subscription failures.
     * Must not be NULL.
     * @param user_data Caller-owned context passed unchanged to every @p callback invocation. May
     * be NULL and must remain valid until the connection shuts down.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_connection_subscribe(
        seanerbus_connection_t* connection, const seanerbus_address_t* address,
        seanerbus_message_callback_t callback, void* user_data, seanerbus_error_t** out_error);

    /**
     * Submits a request and waits asynchronously for the response with the same matching ID.
     *
     * A successful return means the request was accepted for processing, it does not mean a
     * response has been received.
     *
     * @p callback is invoked once with either the borrowed response message or a borrowed detailed
     * error. If shutdown cancels the request before a response arrives, @p callback is invoked
     * with a non-success status and cancellation error.
     *
     * @param connection Connection used to send the request. Must not be NULL.
     * @param message Generic request message. Must not be NULL. Its matching ID identifies the
     * corresponding response.
     * @param callback One-shot completion callback for the response, cancellation, or failure. Must
     * not be NULL.
     * @param user_data Caller-owned context passed unchanged to @p callback. May be NULL and must
     * remain valid until @p callback runs.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_connection_request(
        seanerbus_connection_t* connection, const seanerbus_message_t* message,
        seanerbus_message_callback_t callback, void* user_data, seanerbus_error_t** out_error);

    /**
     * Sends a response as the answer to a request.
     *
     * The wrapper preserves the request matching ID so the remote requester can associate the
     * response with its original request. A successful return means the operation was accepted for
     * asynchronous processing; final delivery status is reported through @p callback.
     *
     * @param connection Connection used to send the response. Must not be NULL.
     * @param request Incoming request message being answered. Must not be NULL.
     * @param response Generic response message to send. Must not be NULL.
     * @param callback Completion callback invoked when response submission succeeds or fails. Must
     * not be NULL.
     * @param user_data Caller-owned context passed unchanged to @p callback. May be NULL and must
     * remain valid until @p callback runs.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_connection_respond_to(
        seanerbus_connection_t* connection, const seanerbus_message_t* request,
        const seanerbus_message_t* response, seanerbus_completion_callback_t callback,
        void* user_data, seanerbus_error_t** out_error);

    /**
     * Registers a request/response service endpoint to the given address.
     *
     * Incoming requests are delivered to @p callback as borrowed message handles. @p callback may
     * answer a received request by calling seanerbus_connection_respond_to() with that request and
     * a newly prepared response.
     *
     * The endpoint remains registered until connection shutdown. Request messages and errors
     * received by @p callback are borrowed and valid only for the callback duration.
     *
     * @param connection Connection on which to register the endpoint. Must not be NULL.
     * @param address Address to register the endpoint on. Must not be NULL.
     * @param callback Repeating callback invoked for incoming requests or endpoint failures. Must
     * not be NULL.
     * @param user_data Caller-owned context passed unchanged to every @p callback invocation. May
     * be NULL and must remain valid until the connection shuts down.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the caller and
     * must be released with seanerbus_error_destroy(). Left unmodified on success. May be NULL if
     * error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_connection_register_endpoint(
        seanerbus_connection_t* connection, const seanerbus_address_t* address,
        seanerbus_message_callback_t callback, void* user_data, seanerbus_error_t** out_error);
#ifdef __cplusplus
}
#endif
#endif // !SEANERBUS_C_CONNECTION_H
