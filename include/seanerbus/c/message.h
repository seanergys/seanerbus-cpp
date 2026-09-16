// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#ifndef SEANERBUS_C_MESSAGE_H
#define SEANERBUS_C_MESSAGE_H

#include <seanerbus/c/export.h>
#include <seanerbus/c/status.h>
#include <seanerbus/c/types.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * Standardized SeanerBUS payload types. These are used to identify the type of the payload in a
     * message. User-defined payload types are greater than or equal to 2^63.
     */
    typedef enum seanerbus_payload_type
    {
        SEANERBUS_PAYLOAD_TIME_VALUE_V1 = 0,
        SEANERBUS_PAYLOAD_RESOLVE_REQ_V1 = 1,
        SEANERBUS_PAYLOAD_RESOLVE_RES_V1 = 2,
        SEANERBUS_PAYLOAD_HELLO_WORLD_REQ_V1 = 3,
        SEANERBUS_PAYLOAD_HELLO_WORLD_RES_V1 = 4,
        SEANERBUS_PAYLOAD_VECTOR_REQ_V1 = 5,
        SEANERBUS_PAYLOAD_VECTOR_RES_V1 = 6,
        SEANERBUS_PAYLOAD_REVERSE_RESOLVE_REQ_V1 = 7,
        SEANERBUS_PAYLOAD_REVERSE_RESOLVE_RES_V1 = 8,
        SEANERBUS_PAYLOAD_FLUX_LIFECYCLE_EVENT_V1 = 9,
        SEANERBUS_PAYLOAD_REGISTER_RESOLVE_REQ_V1 = 10,
        SEANERBUS_PAYLOAD_REGISTER_RESOLVE_RES_V1 = 11,
        SEANERBUS_PAYLOAD_UNREGISTER_RESOLVE_REQ_V1 = 12,
        SEANERBUS_PAYLOAD_UNREGISTER_RESOLVE_RES_V1 = 13,
        SEANERBUS_PAYLOAD_HISTORY_REQ_V1 = 14,
        SEANERBUS_PAYLOAD_HISTORY_RES_V1 = 15,
        SEANERBUS_PAYLOAD_FLUX_CLASSIFY_JOB_REQ_V1 = 16,
        SEANERBUS_PAYLOAD_FLUX_CLASSIFY_JOB_RES_V1 = 17,
        SEANERBUS_PAYLOAD_FLUX_LIFECYCLE_HEARTBEAT_V1 = 18,
        SEANERBUS_PAYLOAD_ERROR_RES_V1 = 19,
        SEANERBUS_PAYLOAD_GET_REQ_V1 = 20,
        SEANERBUS_PAYLOAD_GET_RES_V1 = 21,
        SEANERBUS_PAYLOAD_SET_REQ_V1 = 22,
    } seanerbus_payload_type_t;

    /**
     * Opaque SeanerBUS message handle.
     *
     * Message objects created by seanerbus_message_create() or seanerbus_message_clone() are owned
     * by the caller and must be released with seanerbus_message_destroy() when no longer needed.
     */
    typedef struct seanerbus_message seanerbus_message_t;

    /**
     * Creates a new owned message.
     *
     * The address and payload are copied into the message. If matching_id is 0, SeanerBUS generates
     * a new matching ID. The created message must be released with seanerbus_message_destroy().
     *
     * @param address Address copied into the message. Must not be NULL.
     * @param payload_type Numeric payload type identifier.
     * @param payload Payload bytes copied into the message.
     * @param matching_id Matching ID to use, or 0 to generate one.
     * @param out_message Receives the new owned message. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_message_create(
        const seanerbus_address_t* address, uint64_t payload_type, seanerbus_byte_view_t payload,
        uint64_t matching_id, seanerbus_message_t** out_message, seanerbus_error_t** out_error);

    /**
     * Releases an owned message.
     *
     * Passing NULL is allowed and has no effect.
     *
     * @param message Message to release, or NULL.
     */
    SEANERBUS_C_API void seanerbus_message_destroy(seanerbus_message_t* message);

    /**
     * Creates an owned copy of a message.
     *
     * The returned message must be released with seanerbus_message_destroy().
     *
     * @param message Message to copy. Must not be NULL.
     * @param out_message Receives the new owned message. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_message_clone(const seanerbus_message_t* message,
                                                               seanerbus_message_t** out_message,
                                                               seanerbus_error_t** out_error);

    /**
     * Copies the message address into a new owned address handle.
     *
     * The returned address is owned by the caller and must be destroyed with
     * seanerbus_address_destroy() when no longer needed.
     *
     * @param message Message to inspect. Must not be NULL.
     * @param out_address Receives the new owned address. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t
    seanerbus_message_get_address(const seanerbus_message_t* message,
                                  seanerbus_address_t** out_address, seanerbus_error_t** out_error);

    /**
     * Returns the message matching ID.
     *
     * For request/response messages, a response belongs to the request with the same matching ID.
     *
     * @param message Message to inspect. Must not be NULL.
     * @param out_matching_id Receives the matching ID. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t
    seanerbus_message_get_matching_id(const seanerbus_message_t* message, uint64_t* out_matching_id,
                                      seanerbus_error_t** out_error);

    /**
     * Checks whether the message contains a user-defined payload.
     *
     * User-defined payload types are values greater than or equal to 2^63.
     *
     * @param message Message to inspect. Must not be NULL.
     * @param out_is_user_defined Receives true for user-defined payloads, false otherwise. Must not
     * be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_message_is_user_defined_payload(
        const seanerbus_message_t* message, bool* out_is_user_defined,
        seanerbus_error_t** out_error);

    /**
     * Returns the numeric payload type stored in the message.
     *
     * Values matching seanerbus_payload_type_t are standardized SeanerBUS payload types. Values
     * greater than or equal to 2^63 are user-defined payload types.
     *
     * @param message Message to inspect. Must not be NULL.
     * @param out_payload_type Receives the numeric payload type. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t
    seanerbus_message_get_payload_type(const seanerbus_message_t* message,
                                       uint64_t* out_payload_type, seanerbus_error_t** out_error);

    /**
     * Writes a human-readable payload type description into a caller-provided buffer.
     *
     * The required output size is written to out_size, including the null terminator. If buffer is
     * NULL or buffer_size is too small, no string is written and out_size still receives the
     * required size.
     *
     * @param message Message to inspect. Must not be NULL.
     * @param buffer Destination buffer, or NULL to query the required size.
     * @param buffer_size Size of buffer in bytes.
     * @param out_size Receives the required output size including the null terminator. Must not be
     * NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_message_get_payload_type_as_string(
        const seanerbus_message_t* message, char* buffer, size_t buffer_size, size_t* out_size,
        seanerbus_error_t** out_error);

    /**
     * Returns a borrowed view of the message payload bytes.
     *
     * The returned view remains valid while the message remains alive and unmodified. The caller
     * must not free the returned data pointer.
     *
     * @param message Message to inspect. Must not be NULL.
     * @param out_payload Receives the borrowed payload view. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_message_get_payload(
        const seanerbus_message_t* message, seanerbus_byte_view_t* out_payload,
        seanerbus_error_t** out_error);

#ifdef __cplusplus
}
#endif
#endif // !SEANERBUS_C_MESSAGE_H
