// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#ifndef SEANERBUS_C_TYPES_H
#define SEANERBUS_C_TYPES_H

#include <seanerbus/c/export.h>
#include <seanerbus/c/status.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * Opaque SeanerBUS address handle.
     *
     * Address objects are owned by the caller when created by a create or clone function. Owned
     * addresses must be released with seanerbus_address_destroy().
     */
    typedef struct seanerbus_address seanerbus_address_t;

    /**
     * Borrowed string view.
     *
     * The pointed-to data is not owned by the view and may not be null-terminated unless explicitly
     * documented by the function returning it.
     */
    typedef struct seanerbus_string_view
    {
        const char* data;
        size_t size;
    } seanerbus_string_view_t;

    /**
     * Borrowed byte view.
     *
     * The pointed-to data is not owned by the view.
     */
    typedef struct seanerbus_byte_view
    {
        const void* data;
        size_t size;
    } seanerbus_byte_view_t;

    /**
     * Creates a borrowed string view from a character pointer and size.
     *
     * The view does not own or copy the characters, and they do not need to be null-terminated.
     * The caller must keep the characters alive and unchanged while the view is used. A NULL data
     * pointer is valid only when @p size is zero.
     *
     * @param data First character to view, or NULL when @p size is zero.
     * @param size Number of characters to view.
     * @return A borrowed view of the supplied character range.
     */
    SEANERBUS_C_API seanerbus_string_view_t seanerbus_string_view_from_data(const char* data,
                                                                            size_t size);

    /**
     * Creates a borrowed string view from a null-terminated C string.
     *
     * The view does not own or copy the string. Its size excludes the null terminator. The caller
     * must keep the string alive and unchanged while the view is used. Passing NULL returns an
     * empty view with NULL data and zero size.
     *
     * @param string Null-terminated string to view, or NULL.
     * @return A borrowed view of @p string.
     */
    SEANERBUS_C_API seanerbus_string_view_t seanerbus_string_view_from_c_string(const char* string);

    /**
     * Creates a borrowed byte view from a data pointer and size.
     *
     * The view does not own or copy the data. The caller must keep the data alive and unchanged
     * while the view is used. A NULL data pointer is valid only when @p size is zero.
     *
     * @param data First byte to view, or NULL when @p size is zero.
     * @param size Number of bytes to view.
     * @return A borrowed view of the supplied byte range.
     */
    SEANERBUS_C_API seanerbus_byte_view_t seanerbus_byte_view_from_data(const void* data,
                                                                        size_t size);

    /**
     * Creates a borrowed byte view from a null-terminated C string.
     *
     * The view does not own or copy the string. Its size excludes the null terminator. The caller
     * must keep the string alive and unchanged while the view is used. Passing NULL returns an
     * empty view with NULL data and zero size.
     *
     * @param string Null-terminated string whose bytes to view, or NULL.
     * @return A borrowed view of the bytes in @p string.
     */
    SEANERBUS_C_API seanerbus_byte_view_t seanerbus_byte_view_from_c_string(const char* string);

    /**
     * Creates a new owned random address.
     *
     * The created address must be released with seanerbus_address_destroy().
     *
     * @param out_address Receives the new owned address. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_address_create(seanerbus_address_t** out_address,
                                                                seanerbus_error_t** out_error);

    /**
     * Creates a new owned address from two 64-bit UUID parts.
     *
     * The created address must be released with seanerbus_address_destroy().
     *
     * @param upper Upper 64 bits of the UUID.
     * @param lower Lower 64 bits of the UUID.
     * @param out_address Receives the new owned address. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_address_create_from_u64(
        uint64_t upper, uint64_t lower, seanerbus_address_t** out_address,
        seanerbus_error_t** out_error);

    /**
     * Creates a new owned address from a null-terminated UUID string.
     *
     * The input string is copied. The created address must be released with
     * seanerbus_address_destroy().
     *
     * @param address Null-terminated UUID string. Must not be NULL.
     * @param out_address Receives the new owned address. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_address_create_from_string(
        const char* address, seanerbus_address_t** out_address, seanerbus_error_t** out_error);

    /**
     * Creates a new owned handle for the predefined locator address.
     *
     * The created address must be released with seanerbus_address_destroy().
     *
     * @param out_address Receives the new owned locator address. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_address_create_locator(
        seanerbus_address_t** out_address, seanerbus_error_t** out_error);

    /**
     * Releases an owned address.
     *
     * Passing NULL is allowed and has no effect.
     *
     * @param address Address to release, or NULL.
     */
    SEANERBUS_C_API void seanerbus_address_destroy(seanerbus_address_t* address);

    /**
     * Creates an owned copy of an address.
     *
     * The returned address must be released with seanerbus_address_destroy().
     *
     * @param address Address to copy. Must not be NULL.
     * @param out_address Receives the new owned address. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_address_clone(const seanerbus_address_t* address,
                                                               seanerbus_address_t** out_address,
                                                               seanerbus_error_t** out_error);

    /**
     * Returns the two 64-bit UUID parts of an address.
     *
     * @param address Address to inspect. Must not be NULL.
     * @param out_upper Receives the upper 64 bits. Must not be NULL.
     * @param out_lower Receives the lower 64 bits. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t
    seanerbus_address_get_parts(const seanerbus_address_t* address, uint64_t* out_upper,
                                uint64_t* out_lower, seanerbus_error_t** out_error);

    /**
     * Writes the address as a null-terminated UUID string into a caller-provided buffer.
     *
     * The required output size is written to out_size, including the null terminator. If buffer is
     * NULL or buffer_size is too small, no string is written and out_size still receives the
     * required size.
     *
     * @param address Address to format. Must not be NULL.
     * @param buffer Destination buffer, or NULL to query the required size.
     * @param buffer_size Size of buffer in bytes.
     * @param out_size Receives the required output size including the null terminator. Must not be
     * NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_address_to_string(
        const seanerbus_address_t* address, char* buffer, size_t buffer_size, size_t* out_size,
        seanerbus_error_t** out_error);

#ifdef __cplusplus
}
#endif
#endif // !SEANERBUS_C_TYPES_H
