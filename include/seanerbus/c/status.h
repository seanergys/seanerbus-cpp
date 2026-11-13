// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#ifndef SEANERBUS_C_STATUS_H
#define SEANERBUS_C_STATUS_H

#include <seanerbus/c/export.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * Status values returned by SeanerBUS C API functions.
     *
     * Functions return SEANERBUS_STATUS_OK on success. On failure, fallible synchronous functions
     * additionally report a detailed error through an owned seanerbus_error_t** out_error
     * parameter; asynchronous completion callbacks report a detailed error through a borrowed
     * seanerbus_error_t* argument.
     */
    typedef enum seanerbus_status
    {
        /** Operation completed successfully. */
        SEANERBUS_STATUS_OK = 0,

        /** A required pointer was NULL or an input value was invalid. */
        SEANERBUS_STATUS_INVALID_ARGUMENT = 1,

        /** Memory allocation failed. */
        SEANERBUS_STATUS_ALLOCATION_FAILED = 2,

        /** The object state does not allow the requested operation. */
        SEANERBUS_STATUS_INVALID_STATE = 3,

        /** The SeanerBUS backend returned an operation error. */
        SEANERBUS_STATUS_BACKEND_ERROR = 4,

        /** A C++ exception was translated at the C ABI boundary. */
        SEANERBUS_STATUS_EXCEPTION = 5,

        /** An unknown error occurred. */
        SEANERBUS_STATUS_UNKNOWN_ERROR = 6,
    } seanerbus_status_t;

    /**
     * SeanerBUS error handle.
     *
     * Error handles are opaque. Unless a function explicitly documents otherwise, pointers to
     * seanerbus_error_t received through a callback are borrowed and valid only for the duration of
     * the callback that receives them; use seanerbus_error_clone() to retain one beyond the
     * callback. Error handles produced through an out_error parameter are owned by the caller and
     * must be released with seanerbus_error_destroy().
     */
    typedef struct seanerbus_error seanerbus_error_t;

    /**
     * Creates an owned copy of an error.
     *
     * Use this to retain a borrowed callback error beyond the lifetime of the callback that
     * received it. The returned error must be released with seanerbus_error_destroy().
     *
     * @param error Error to copy. Must not be NULL.
     * @param out_error Receives the new owned error. Must not be NULL.
     * Its value is set to NULL before the copy is attempted, so it is NULL if
     * the function returns an error status.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_error_clone(const seanerbus_error_t* error,
                                                             seanerbus_error_t** out_error);

    SEANERBUS_C_API seanerbus_status_t seanerbus_error_create(const char* err, int error_code,
                                                              seanerbus_error_t** out_error);

    /**
     * Releases an owned error.
     *
     * Passing NULL is allowed and has no effect. Do not call this on a borrowed error received
     * through a callback unless it was first cloned with seanerbus_error_clone().
     *
     * @param error Error to release, or NULL.
     */
    SEANERBUS_C_API void seanerbus_error_destroy(seanerbus_error_t* error);

    /**
     * Returns the human-readable error message for the given error handle.
     *
     * The returned pointer is borrowed and remains valid only as long as the error handle remains
     * valid. The caller must not free it.
     *
     * @param error Borrowed error handle. May be NULL.
     * @return A null-terminated error string, or an empty string if the error is NULL.
     */
    SEANERBUS_C_API const char* seanerbus_error_message(const seanerbus_error_t* error);

    /**
     * Returns the numeric error code stored in a borrowed error handle.
     *
     * @param error Borrowed error handle. May be NULL.
     * @return The numeric error code, or -1 if the error is NULL or no code is available.
     */
    SEANERBUS_C_API int32_t seanerbus_error_code(const seanerbus_error_t* error);

#ifdef __cplusplus
}
#endif

#endif // !SEANERBUS_C_STATUS_H
