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
     * Opaque SeanerBUS entity handle.
     *
     * Entity objects are owned by the caller when created by a create or clone function. Owned
     * entities must be released with seanerbus_entity_destroy().
     */
    typedef struct seanerbus_entity seanerbus_entity_t;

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
     * Creates a new owned random entity.
     *
     * The created entity must be released with seanerbus_entity_destroy().
     *
     * @param out_entity Receives the new owned entity. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_entity_create(seanerbus_entity_t** out_entity,
                                                               seanerbus_error_t** out_error);

    /**
     * Creates a new owned entity from two 64-bit UUID parts.
     *
     * The created entity must be released with seanerbus_entity_destroy().
     *
     * @param upper Upper 64 bits of the UUID.
     * @param lower Lower 64 bits of the UUID.
     * @param out_entity Receives the new owned entity. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_entity_create_from_u64(
        uint64_t upper, uint64_t lower, seanerbus_entity_t** out_entity,
        seanerbus_error_t** out_error);

    /**
     * Creates a new owned entity from a null-terminated UUID string.
     *
     * The input string is copied. The created entity must be released with
     * seanerbus_entity_destroy().
     *
     * @param entity Null-terminated UUID string. Must not be NULL.
     * @param out_entity Receives the new owned entity. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_entity_create_from_string(
        const char* entity, seanerbus_entity_t** out_entity, seanerbus_error_t** out_error);

    /**
     * Creates a new owned handle for the predefined locator entity.
     *
     * The created entity must be released with seanerbus_entity_destroy().
     *
     * @param out_entity Receives the new owned locator entity. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t
    seanerbus_entity_create_locator(seanerbus_entity_t** out_entity, seanerbus_error_t** out_error);

    /**
     * Releases an owned entity.
     *
     * Passing NULL is allowed and has no effect.
     *
     * @param entity Entity to release, or NULL.
     */
    SEANERBUS_C_API void seanerbus_entity_destroy(seanerbus_entity_t* entity);

    /**
     * Creates an owned copy of an entity.
     *
     * The returned entity must be released with seanerbus_entity_destroy().
     *
     * @param entity Entity to copy. Must not be NULL.
     * @param out_entity Receives the new owned entity. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_entity_clone(const seanerbus_entity_t* entity,
                                                              seanerbus_entity_t** out_entity,
                                                              seanerbus_error_t** out_error);

    /**
     * Returns the two 64-bit UUID parts of an entity.
     *
     * @param entity Entity to inspect. Must not be NULL.
     * @param out_upper Receives the upper 64 bits. Must not be NULL.
     * @param out_lower Receives the lower 64 bits. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_entity_get_parts(const seanerbus_entity_t* entity,
                                                                  uint64_t* out_upper,
                                                                  uint64_t* out_lower,
                                                                  seanerbus_error_t** out_error);

    /**
     * Writes the entity as a null-terminated UUID string into a caller-provided buffer.
     *
     * The required output size is written to out_size, including the null terminator. If buffer is
     * NULL or buffer_size is too small, no string is written and out_size still receives the
     * required size.
     *
     * @param entity Entity to format. Must not be NULL.
     * @param buffer Destination buffer, or NULL to query the required size.
     * @param buffer_size Size of buffer in bytes.
     * @param out_size Receives the required output size including the null terminator. Must not be
     * NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_entity_to_string(const seanerbus_entity_t* entity,
                                                                  char* buffer, size_t buffer_size,
                                                                  size_t* out_size,
                                                                  seanerbus_error_t** out_error);

#ifdef __cplusplus
}
#endif
#endif // !SEANERBUS_C_TYPES_H
