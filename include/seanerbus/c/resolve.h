// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT
#ifndef SEANERBUS_C_RESOLVE_H
#define SEANERBUS_C_RESOLVE_H

#include "seanerbus/c/connection.h"
#include "seanerbus/c/export.h"
#include "seanerbus/c/status.h"
#include "seanerbus/c/types.h"

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * One key/value entry of a name map. Reuse the existing string-view type so inputs need not be
     * null-terminated. The wrapper copies entries into C++ strings before request submission
     * returns.
     */
    typedef struct seanerbus_name_entry
    {
        seanerbus_string_view_t key;
        seanerbus_string_view_t value;
    } seanerbus_name_entry_t;

    /**
     * Creates a borrowed name-map entry from two string views.
     *
     * The entry does not own or copy either view or their data. The caller must keep both
     * underlying strings alive and unchanged while the entry is used.
     *
     * @param key Borrowed name-map key view.
     * @param value Borrowed name-map value view.
     * @return A borrowed name-map entry containing @p key and @p value.
     */
    SEANERBUS_C_API seanerbus_name_entry_t
    seanerbus_name_entry_from_views(seanerbus_string_view_t key, seanerbus_string_view_t value);

    /**
     * Creates a borrowed name-map entry from two null-terminated C strings.
     *
     * The entry does not own or copy either string. Its key and value sizes exclude their null
     * terminators. The caller must keep both strings alive and unchanged while the entry is used.
     * Passing NULL for either string produces an empty view with NULL data and zero size.
     *
     * @param key Null-terminated name-map key, or NULL.
     * @param value Null-terminated name-map value, or NULL.
     * @return A borrowed name-map entry containing views of @p key and @p value.
     */
    SEANERBUS_C_API seanerbus_name_entry_t seanerbus_name_entry_from_c_strings(const char* key,
                                                                               const char* value);

    /**
     * Callback invoked when an asynchronous resolve operation completes.
     *
     * On success, status is SEANERBUS_STATUS_OK, error is NULL, and entities contains
     * entity_count borrowed entities. entities is NULL when entity_count is zero. On failure,
     * status is non-OK, entities is NULL, entity_count is zero, and error contains a borrowed
     * detailed error when available. The connection, entities, individual entity handles, and
     * error are valid only for the duration of the callback. user_data is passed through unchanged
     * and may be NULL.
     *
     * @param connection Borrowed connection that completed the operation.
     * @param status Completion status.
     * @param entities Borrowed array of borrowed resolved entities, or NULL when
     * entity_count is zero or on failure.
     * @param entity_count Number of entities in @p entities.
     * @param error Borrowed detailed error, or NULL on success or when unavailable.
     * @param user_data Caller-provided context pointer.
     */
    typedef void (*seanerbus_resolve_callback_t)(seanerbus_connection_t* connection,
                                                 seanerbus_status_t status,
                                                 const seanerbus_entity_t* const* entities,
                                                 size_t entity_count,
                                                 const seanerbus_error_t* error, void* user_data);

    /**
     * Callback invoked when an asynchronous reverse-resolve operation completes.
     *
     * On success, status is SEANERBUS_STATUS_OK, error is NULL, and name_entries contains
     * name_entry_count borrowed key/value entries. name_entries is NULL when name_entry_count is
     * zero. On failure, status is non-OK, name_entries is NULL, name_entry_count is zero, and
     * error contains a borrowed detailed error when available. The connection, name entry array,
     * key/value views, and error are valid only for the duration of the callback. user_data is
     * passed through unchanged and may be NULL.
     *
     * @param connection Borrowed connection that completed the operation.
     * @param status Completion status.
     * @param name_entries Borrowed array of borrowed name-map entries, or NULL when
     * name_entry_count is zero or on failure.
     * @param name_entry_count Number of entries in @p name_entries.
     * @param error Borrowed detailed error, or NULL on success or when unavailable.
     * @param user_data Caller-provided context pointer.
     */
    typedef void (*seanerbus_reverse_resolve_callback_t)(seanerbus_connection_t* connection,
                                                         seanerbus_status_t status,
                                                         const seanerbus_name_entry_t* name_entries,
                                                         size_t name_entry_count,
                                                         const seanerbus_error_t* error,
                                                         void* user_data);

    /**
     * Asynchronously resolves a name map into a set of entities.
     *
     * A successful return means the request was accepted; the eventual result is delivered through
     * @p callback.
     *
     * @param connection Connection used to resolve the name map. Must not be NULL.
     * @param name_entries Array of name map entries to resolve. May be NULL if
     * name_entry_count is zero. Each key and value data pointer must otherwise be non-NULL.
     * @param name_entry_count Number of entries in the @p name_entries array. May be zero.
     * @param callback Completion callback invoked when resolution succeeds or fails. Must not be
     * NULL.
     * @param user_data Caller-owned context passed unchanged to @p callback. May be NULL and must
     * outlive the asynchronous operation.
     * @param out_error Receives a newly allocated error handle on immediate failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on successful
     * submission. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on successful submission, or an error status on immediate
     * failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_resolve(seanerbus_connection_t* connection,
                                                         const seanerbus_name_entry_t* name_entries,
                                                         size_t name_entry_count,
                                                         seanerbus_resolve_callback_t callback,
                                                         void* user_data,
                                                         seanerbus_error_t** out_error);

    /**
     * Asynchronously reverse-resolves an entity into its associated name map.
     *
     * A successful return means the request was accepted; the eventual result is delivered through
     * @p callback.
     *
     * @param connection Connection used to reverse-resolve the entity. Must not be NULL.
     * @param entity Entity to reverse-resolve. Must not be NULL.
     * @param callback Completion callback invoked when reverse-resolution succeeds or fails. Must
     * not be NULL.
     * @param user_data Caller-owned context passed unchanged to @p callback. May be NULL and must
     * outlive the asynchronous operation.
     * @param out_error Receives a newly allocated error handle on immediate failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on successful
     * submission. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on successful submission, or an error status on immediate
     * failure.
     */
    SEANERBUS_C_API seanerbus_status_t
    seanerbus_reverse_resolve(seanerbus_connection_t* connection, const seanerbus_entity_t* entity,
                              seanerbus_reverse_resolve_callback_t callback, void* user_data,
                              seanerbus_error_t** out_error);

    /**
     * Asynchronously registers a name-to-entity mapping with the naming service.
     *
     * A successful return means the request was accepted; the eventual backend outcome is delivered
     * through @p callback.
     *
     * @param connection Connection used to register the mapping. Must not be NULL.
     * @param name_entries Array of name map entries to register. May be NULL if name_entry_count
     * is zero. Each key and value data pointer must otherwise be non-NULL.
     * @param name_entry_count Number of entries in the @p name_entries array. May be zero.
     * @param entity Entity to associate with the name map. Must not be NULL. It is read during
     * submission.
     * @param callback Completion callback invoked when registration succeeds or fails. Must not be
     * NULL.
     * @param user_data Caller-owned context passed unchanged to @p callback. May be NULL and must
     * outlive the asynchronous operation.
     * @param out_error Receives a newly allocated error handle on immediate failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on successful
     * submission. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on successful submission, or an error status on immediate
     * failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_register_resolve(
        seanerbus_connection_t* connection, const seanerbus_name_entry_t* name_entries,
        size_t name_entry_count, const seanerbus_entity_t* entity,
        seanerbus_completion_callback_t callback, void* user_data, seanerbus_error_t** out_error);

    /**
     * Asynchronously unregisters mappings associated with an entity from the naming service.
     *
     * A successful return means the request was accepted; the eventual backend outcome is delivered
     * through @p callback.
     *
     * @param connection Connection used to unregister mappings. Must not be NULL.
     * @param entity Entity whose mappings are to be removed. Must not be NULL. It is read during
     * submission.
     * @param callback Completion callback invoked when unregistration succeeds or fails. Must not
     * be NULL.
     * @param user_data Caller-owned context passed unchanged to @p callback. May be NULL and must
     * outlive the asynchronous operation.
     * @param out_error Receives a newly allocated error handle on immediate failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on successful
     * submission. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on successful submission, or an error status on immediate
     * failure.
     */
    SEANERBUS_C_API seanerbus_status_t seanerbus_unregister_resolve(
        seanerbus_connection_t* connection, const seanerbus_entity_t* entity,
        seanerbus_completion_callback_t callback, void* user_data, seanerbus_error_t** out_error);
#ifdef __cplusplus
}
#endif
#endif // !SEANERBUS_C_RESOLVE_H
