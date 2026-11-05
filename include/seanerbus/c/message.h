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

/**
 * @file
 * Generic messages and typed Cap'n Proto payload readers and builders.
 *
 * Typed payloads are available for TimeValueV1, GetReqV1, GetResV1, SetReqV1, ErrorResV1, and
 * FluxLifecycleEventV2. FluxLifecycleRLiteNode and FluxError wrap nested structs.
 * The schema type and field names retain their capitalization in C function names.
 *
 * Unlike the generic message functions, the typed wrappers do not validate NULL
 * arguments. Except for destroy functions, all handle and output pointers must
 * be non-NULL, including error outputs. Status-returning wrappers leave outputs unmodified on
 * success or failure unless they produce the corresponding result or error.
 *
 * Field accessors without a status return do not translate C++ exceptions.
 * Callers must supply valid handles, schema data, and list indices.
 */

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
     * The entity and payload are copied into the message. If matching_id is 0, SeanerBUS generates
     * a new matching ID. The created message must be released with seanerbus_message_destroy().
     *
     * @param entity Entity copied into the message. Must not be NULL.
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
        const seanerbus_entity_t* entity, uint64_t payload_type, seanerbus_byte_view_t payload,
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
     * Copies the message entity into a new owned entity handle.
     *
     * The returned entity is owned by the caller and must be destroyed with
     * seanerbus_entity_destroy() when no longer needed.
     *
     * @param message Message to inspect. Must not be NULL.
     * @param out_entity Receives the new owned entity. Must not be NULL.
     * @param out_error Receives a newly allocated error handle on failure. Owned by the
     * caller and must be released with seanerbus_error_destroy(). Left unmodified on
     * success. May be NULL if error details are not needed.
     * @return SEANERBUS_STATUS_OK on success, or an error status on failure.
     */
    SEANERBUS_C_API seanerbus_status_t
    seanerbus_message_get_entity(const seanerbus_message_t* message,
                                 seanerbus_entity_t** out_entity, seanerbus_error_t** out_error);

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

/**
 * Declares opaque handles and lifecycle functions for a typed message payload.
 *
 * @param payload_name Cap'n Proto schema type with a message type identifier.
 */
#define DECLARE_PAYLOAD(payload_name)                                                              \
    /** Owned reader with its own copy of the decoded payload. */                                  \
    typedef struct seanerbus_##payload_name##_reader seanerbus_##payload_name##_reader_t;          \
    /** Owned builder containing a new payload of this schema type. */                             \
    typedef struct seanerbus_##payload_name##_builder seanerbus_##payload_name##_builder_t;        \
                                                                                                   \
    /**                                                                                            \
       Decodes a message into a new owned payload reader.                                          \
       Checks the payload type and copies the decoded data. The message need not                   \
       remain alive after this call. Destroy the reader with its reader_destroy function.          \
       @param message Message to decode. Must not be NULL.                                         \
       @param payload Receives the owned reader on success. Must not be NULL.                      \
       @param error Receives an owned error on failure. Must not be NULL.                          \
       Release the error with seanerbus_error_destroy(). Left unmodified on success.               \
       @return SEANERBUS_STATUS_OK on success, or SEANERBUS_STATUS_EXCEPTION if                    \
       decoding, type checking, or allocation throws a standard exception.                         \
     */                                                                                            \
    SEANERBUS_C_API seanerbus_status_t seanerbus_message_as_##payload_name##_reader(               \
        const seanerbus_message_t* message, seanerbus_##payload_name##_reader_t** payload,         \
        seanerbus_error_t** error);                                                                \
    /**                                                                                            \
       Releases an owned payload reader and its decoded data.                                      \
       @param reader Reader to release, or NULL. Invalidates borrowed strings and nested readers.  \
     */                                                                                            \
    void seanerbus_##payload_name##_reader_destroy(seanerbus_##payload_name##_reader_t* reader);   \
                                                                                                   \
    /**                                                                                            \
       Creates an owned payload builder with schema-default field values.                          \
       @param builder Receives the owned builder. Must not be NULL.                                \
       Release it with its builder_destroy function.                                               \
       @param error Receives an owned error on failure. Must not be NULL.                          \
       Release the error with seanerbus_error_destroy(). Left unmodified on success.               \
       @return SEANERBUS_STATUS_OK on success, or SEANERBUS_STATUS_EXCEPTION                       \
       if allocation or initialization throws a standard exception.                                \
     */                                                                                            \
    SEANERBUS_C_API seanerbus_status_t seanerbus_##payload_name##_builder_create(                  \
        seanerbus_##payload_name##_builder_t** builder, seanerbus_error_t** error);                \
                                                                                                   \
    /**                                                                                            \
       Releases an owned payload builder and its storage.                                          \
       @param builder Builder to release, or NULL. Invalidates nested builder views.               \
     */                                                                                            \
    SEANERBUS_C_API void seanerbus_##payload_name##_builder_destroy(                               \
        seanerbus_##payload_name##_builder_t* builder);                                            \
    /**                                                                                            \
       Serializes a payload into a new owned message.                                              \
       Copies the entity and serialized data, sets the schema's payload type, and                  \
       generates a matching ID. The builder remains usable and is not consumed.                    \
       @param builder Builder to serialize. Must not be NULL.                                      \
       @param entity Entity copied into the message. Must not be NULL.                             \
       @param msg Receives the owned message. Must not be NULL.                                    \
       Release it with seanerbus_message_destroy().                                                \
       @param out_err Receives an owned error on failure. Must not be NULL.                        \
       Release the error with seanerbus_error_destroy(). Left unmodified on success.               \
       @return SEANERBUS_STATUS_OK on success, or SEANERBUS_STATUS_EXCEPTION                       \
       if serialization or allocation throws a standard exception.                                 \
     */                                                                                            \
    SEANERBUS_C_API seanerbus_status_t seanerbus_##payload_name##_builder_to_message(              \
        seanerbus_##payload_name##_builder_t* builder, seanerbus_entity_t* entity,                 \
        seanerbus_message_t** msg, seanerbus_error_t** out_err);

/**
 * Declares value-copying accessors for a numeric schema field.
 *
 * @param payload_name Schema type containing the field.
 * @param field_name Field name with its first letter capitalized.
 * @param field_type C scalar type corresponding to the schema field.
 */
#define DECLARE_CAPNP_PRIMITIVE_FIELD(payload_name, field_name, field_type)                        \
    /**                                                                                            \
       Returns the field value, or its schema default if unset.                                    \
       @param reader Reader to inspect. Must not be NULL.                                          \
       @return A copy of the field value.                                                          \
     */                                                                                            \
    field_type seanerbus_##payload_name##_get_##field_name(                                        \
        seanerbus_##payload_name##_reader_t* reader);                                              \
    /**                                                                                            \
       Sets the field value.                                                                       \
       @param builder Builder to modify. Must not be NULL.                                         \
       @param field Value copied into the field.                                                   \
     */                                                                                            \
    void seanerbus_##payload_name##_set_##field_name(                                              \
        seanerbus_##payload_name##_builder_t* builder, field_type field);

/**
 * Declares presence, read, and write accessors for a text field.
 *
 * @param payload_name Schema type containing the field.
 * @param field_name Field name with its first letter capitalized.
 */
#define DECLARE_CAPNP_STRING_FIELD(payload_name, field_name)                                       \
    /**                                                                                            \
       Checks whether the text field has a non-null Cap'n Proto pointer.                           \
       @param reader Reader to inspect. Must not be NULL.                                          \
       @return true if the field is present. This does not test whether the string is empty.       \
     */                                                                                            \
    bool seanerbus_##payload_name##_has_##field_name(seanerbus_##payload_name##_reader_t* reader); \
    /**                                                                                            \
       Returns a borrowed, null-terminated string, or the schema default if unset.                 \
       @param reader Reader to inspect. Must not be NULL.                                          \
       @return String valid while the reader and its backing storage remain alive.                 \
       The caller must not free the returned pointer.                                              \
     */                                                                                            \
    const char* seanerbus_##payload_name##_get_##field_name(                                       \
        seanerbus_##payload_name##_reader_t* reader);                                              \
    /**                                                                                            \
       Copies a null-terminated string into the text field.                                        \
       @param builder Builder to modify. Must not be NULL.                                         \
       @param field String to copy. Must not be NULL. Need not outlive this call.                  \
     */                                                                                            \
    void seanerbus_##payload_name##_set_##field_name(                                              \
        seanerbus_##payload_name##_builder_t* builder, const char* field);

/**
 * Declares accessors that convert between C and schema enum values.
 *
 * @param payload_name Schema type containing the field.
 * @param field_name Field name with its first letter capitalized.
 * @param enum_type C enum whose numeric values match the schema enum.
 */
#define DECLARE_CAPNP_ENUM_FIELD(payload_name, field_name, enum_type)                              \
    /**                                                                                            \
       Returns the field's enum value without checking whether it is a known enumerator.           \
       @param reader Reader to inspect. Must not be NULL.                                          \
       @return The stored enum value, or its schema default if unset.                              \
     */                                                                                            \
    enum_type seanerbus_##payload_name##_get_##field_name(                                         \
        seanerbus_##payload_name##_reader_t* reader);                                              \
    /**                                                                                            \
       Sets the field's enum value.                                                                \
       @param builder Builder to modify. Must not be NULL.                                         \
       @param field Enum value converted to the corresponding schema enum.                         \
     */                                                                                            \
    void seanerbus_##payload_name##_set_##field_name(                                              \
        seanerbus_##payload_name##_builder_t* builder, enum_type field);

/**
 * Declares accessors for a nested struct field.
 *
 * Returned handles are owned wrappers over borrowed parent storage, not independent
 * copies. Destroy each wrapper with the nested type's reader_destroy or
 * builder_destroy function before releasing its parent.
 *
 * @param payload_name Schema type containing the field.
 * @param field_name Field name with its first letter capitalized.
 * @param capnp_struct_name Schema type of the nested struct.
 */
#define DECLARE_CAPNP_STRUCT_FIELD(payload_name, field_name, capnp_struct_name)                    \
    /**                                                                                            \
       Checks whether the nested struct field has a non-null Cap'n Proto pointer.                  \
       @param reader Reader to inspect. Must not be NULL.                                          \
       @return true if the field is present.                                                       \
     */                                                                                            \
    bool seanerbus_##payload_name##_has_##field_name(seanerbus_##payload_name##_reader_t* reader); \
    /**                                                                                            \
       Creates an owned reader wrapper over the nested struct without copying it.                  \
       @param parent Parent reader. Must not be NULL and must outlive the returned reader.         \
       @param reader Receives the owned wrapper. Must not be NULL.                                 \
       @param out_err Receives an owned error on failure. Must not be NULL.                        \
       Release the error with seanerbus_error_destroy(). Left unmodified on success.               \
       @return SEANERBUS_STATUS_OK on success, or SEANERBUS_STATUS_EXCEPTION                       \
       if access or allocation throws a standard exception.                                        \
     */                                                                                            \
    seanerbus_status_t seanerbus_##payload_name##_get_##field_name(                                \
        seanerbus_##payload_name##_reader_t* parent,                                               \
        seanerbus_##capnp_struct_name##_reader_t** reader, seanerbus_error_t** out_err);           \
    /**                                                                                            \
       Creates an owned builder wrapper that modifies the nested struct in place.                  \
       @param parent Parent builder. Must not be NULL and must outlive the returned builder.       \
       @param builder Receives the owned wrapper. Must not be NULL.                                \
       @param out_err Receives an owned error on failure. Must not be NULL.                        \
       Release the error with seanerbus_error_destroy(). Left unmodified on success.               \
       @return SEANERBUS_STATUS_OK on success, or SEANERBUS_STATUS_EXCEPTION                       \
       if access or allocation throws a standard exception.                                        \
     */                                                                                            \
    seanerbus_status_t seanerbus_##payload_name##_get_##field_name##_builder(                      \
        seanerbus_##payload_name##_builder_t* parent,                                              \
        seanerbus_##capnp_struct_name##_builder_t** builder, seanerbus_error_t** out_err);

/**
 * Declares opaque handles and lifecycle functions for a nested schema type.
 *
 * A builder created directly owns its storage. Handles returned by parent-field
 * accessors borrow the parent's storage. Releasing a borrowed-storage wrapper
 * does not release or remove the parent's field.
 *
 * @param capnp_struct_name Cap'n Proto struct type.
 */
#define DECLARE_CAPNP_STRUCT(capnp_struct_name)                                                    \
    /** Owned reader wrapper over borrowed parent storage. */                                      \
    typedef struct seanerbus_##capnp_struct_name##_reader                                          \
        seanerbus_##capnp_struct_name##_reader_t;                                                  \
    /** Owned builder wrapper with independent or borrowed storage, depending on its origin. */    \
    typedef struct seanerbus_##capnp_struct_name##_builder                                         \
        seanerbus_##capnp_struct_name##_builder_t;                                                 \
    /**                                                                                            \
       Creates a standalone owned builder with schema-default field values.                        \
       @param builder Receives the owned builder. Must not be NULL.                                \
       @param error Receives an owned error on failure. Must not be NULL.                          \
       Release the error with seanerbus_error_destroy(). Left unmodified on success.               \
       @return SEANERBUS_STATUS_OK on success, or SEANERBUS_STATUS_EXCEPTION                       \
       if allocation or initialization throws a standard exception.                                \
     */                                                                                            \
    seanerbus_status_t seanerbus_##capnp_struct_name##_builder_create(                             \
        seanerbus_##capnp_struct_name##_builder_t** builder, seanerbus_error_t** error);           \
    /**                                                                                            \
       Releases a builder wrapper and any storage it owns.                                         \
       @param builder Builder to release, or NULL. Borrowed parent storage remains unchanged.      \
     */                                                                                            \
    void seanerbus_##capnp_struct_name##_builder_destroy(                                          \
        seanerbus_##capnp_struct_name##_builder_t* builder);                                       \
    /**                                                                                            \
       Releases a reader wrapper without releasing its parent's storage.                           \
       @param reader Reader to release, or NULL.                                                   \
     */                                                                                            \
    void seanerbus_##capnp_struct_name##_reader_destroy(                                           \
        seanerbus_##capnp_struct_name##_reader_t* reader);

/**
 * Declares indexed accessors for a list of nested structs.
 *
 * Initialize the list before obtaining element builders. Each returned element
 * handle owns only its wrapper and borrows the parent's storage. Release element
 * wrappers before their parent, and do not replace the list while using them.
 *
 * @param payload_name Schema type containing the list.
 * @param field_name List field name with its first letter capitalized.
 * @param capnp_struct_name Schema type of each list element.
 */
#define DECLARE_CAPNP_STRUCT_LIST_FIELD(payload_name, field_name, capnp_struct_name)               \
    /**                                                                                            \
       Checks whether the list field has a non-null Cap'n Proto pointer.                           \
       @param reader Reader to inspect. Must not be NULL.                                          \
       @return true if the list is present, even if it is empty.                                   \
     */                                                                                            \
    bool seanerbus_##payload_name##_has_##field_name(seanerbus_##payload_name##_reader_t* reader); \
    /**                                                                                            \
       Returns the number of list elements.                                                        \
       @param reader Reader to inspect. Must not be NULL.                                          \
       @return The list length, or zero if unset.                                                  \
     */                                                                                            \
    size_t seanerbus_##payload_name##_##field_name##_size(                                         \
        seanerbus_##payload_name##_reader_t* reader);                                              \
    /**                                                                                            \
       Creates an owned reader wrapper over one list element without copying it.                   \
       @param parent Parent reader. Must not be NULL and must outlive the returned reader.         \
       @param idx Zero-based index. Must be less than the list size.                               \
       @param reader Receives the owned wrapper. Must not be NULL.                                 \
       Release it with the element type's reader_destroy function.                                 \
       @param out_err Receives an owned error on failure. Must not be NULL.                        \
       Release the error with seanerbus_error_destroy(). Left unmodified on success.               \
       @return SEANERBUS_STATUS_OK on success, or SEANERBUS_STATUS_EXCEPTION                       \
       if access or allocation throws a standard exception.                                        \
     */                                                                                            \
    seanerbus_status_t seanerbus_##payload_name##_get_##field_name(                                \
        seanerbus_##payload_name##_reader_t* parent, size_t idx,                                   \
        seanerbus_##capnp_struct_name##_reader_t** reader, seanerbus_error_t** out_err);           \
    /**                                                                                            \
       Replaces the list with the requested number of schema-default elements.                     \
       @param builder Parent builder to modify. Must not be NULL.                                  \
       @param size Number of elements, within Cap'n Proto's list-size limits.                      \
       @param out_err Receives an owned error on failure. Must not be NULL.                        \
       Release the error with seanerbus_error_destroy(). Left unmodified on success.               \
       @return SEANERBUS_STATUS_OK on success, or SEANERBUS_STATUS_EXCEPTION                       \
       if initialization throws a standard exception.                                              \
     */                                                                                            \
    seanerbus_status_t seanerbus_##payload_name##_init_##field_name(                               \
        seanerbus_##payload_name##_builder_t* builder, size_t size, seanerbus_error_t** out_err);  \
    /**                                                                                            \
       Creates an owned builder wrapper that modifies one list element in place.                   \
       @param parent Parent builder. Must not be NULL and must outlive the returned builder.       \
       @param idx Zero-based index. Must be less than the initialized list size.                   \
       @param builder Receives the owned wrapper. Must not be NULL.                                \
       Release it with the element type's builder_destroy function.                                \
       @param out_err Receives an owned error on failure. Must not be NULL.                        \
       Release the error with seanerbus_error_destroy(). Left unmodified on success.               \
       @return SEANERBUS_STATUS_OK on success, or SEANERBUS_STATUS_EXCEPTION                       \
       if access or allocation throws a standard exception.                                        \
     */                                                                                            \
    seanerbus_status_t seanerbus_##payload_name##_get_##field_name##_builder(                      \
        seanerbus_##payload_name##_builder_t* parent, size_t idx,                                  \
        seanerbus_##capnp_struct_name##_builder_t** builder, seanerbus_error_t** out_err);

/**
 * Declares indexed accessors for a list of text values.
 *
 * Initialize the list before setting elements. Setters copy strings; getters
 * return borrowed strings backed by the reader's storage.
 *
 * @param payload_name Schema type containing the list.
 * @param field_name List field name with its first letter capitalized.
 */
#define DECLARE_CAPNP_STRING_LIST_FIELD(payload_name, field_name)                                  \
    /**                                                                                            \
       Checks whether the list field has a non-null Cap'n Proto pointer.                           \
       @param reader Reader to inspect. Must not be NULL.                                          \
       @return true if the list is present, even if it is empty.                                   \
     */                                                                                            \
    bool seanerbus_##payload_name##_has_##field_name(seanerbus_##payload_name##_reader_t* reader); \
    /**                                                                                            \
       Returns the number of list elements.                                                        \
       @param reader Reader to inspect. Must not be NULL.                                          \
       @return The list length, or zero if unset.                                                  \
     */                                                                                            \
    size_t seanerbus_##payload_name##_##field_name##_size(                                         \
        seanerbus_##payload_name##_reader_t* reader);                                              \
    /**                                                                                            \
       Returns a borrowed, null-terminated string from the list.                                   \
       @param reader Reader to inspect. Must not be NULL.                                          \
       @param idx Zero-based index. Must be less than the list size.                               \
       @return String valid while the reader and its backing storage remain alive.                 \
       The caller must not free the returned pointer.                                              \
     */                                                                                            \
    const char* seanerbus_##payload_name##_get_##field_name(                                       \
        seanerbus_##payload_name##_reader_t* reader, uint64_t idx);                                \
    /**                                                                                            \
       Copies a null-terminated string into an existing list element.                              \
       @param builder Builder to modify. Must not be NULL.                                         \
       @param idx Zero-based index. Must be less than the initialized list size.                   \
       @param field String to copy. Must not be NULL. Need not outlive this call.                  \
     */                                                                                            \
    void seanerbus_##payload_name##_set_##field_name(                                              \
        seanerbus_##payload_name##_builder_t* builder, uint64_t idx, const char* field);           \
    /**                                                                                            \
       Replaces the list with the requested number of empty text elements.                         \
       @param builder Builder to modify. Must not be NULL.                                         \
       @param size Number of elements, within Cap'n Proto's list-size limits.                      \
     */                                                                                            \
    void seanerbus_##payload_name##_init_##field_name(                                             \
        seanerbus_##payload_name##_builder_t* builder, uint64_t size);

    /** Typed time/value payload with a uint64_t Time and a double Value. */
    DECLARE_PAYLOAD(TimeValueV1)
    DECLARE_CAPNP_PRIMITIVE_FIELD(TimeValueV1, Time, uint64_t);
    DECLARE_CAPNP_PRIMITIVE_FIELD(TimeValueV1, Value, double);

    /**
     * Fieldless typed request to read an entity's value.
     *
     * The destination entity identifies what to read. The builder serializes a
     * Cap'n Proto GetReqV1, not a zero-byte payload. Replies use GetResV1 on
     * success or ErrorResV1 on failure.
     */
    DECLARE_PAYLOAD(GetReqV1)

    /** Typed request to set a uint64_t Value on an entity. */
    DECLARE_PAYLOAD(SetReqV1)
    DECLARE_CAPNP_PRIMITIVE_FIELD(SetReqV1, Value, uint64_t);

    /**
     * Typed response with an ErrorCode and an optional What description.
     *
     * ErrorCode 0 indicates success, 1 indicates a wrong schema, and values greater
     * than or equal to 2^63 are use-case-specific errors.
     */
    DECLARE_PAYLOAD(ErrorResV1)
    DECLARE_CAPNP_PRIMITIVE_FIELD(ErrorResV1, ErrorCode, uint64_t);
    DECLARE_CAPNP_STRING_FIELD(ErrorResV1, What)

    DECLARE_PAYLOAD(GetResV1)
    DECLARE_CAPNP_PRIMITIVE_FIELD(GetResV1, Value, uint64_t);
    DECLARE_CAPNP_PRIMITIVE_FIELD(GetResV1, Time, uint64_t);

    /** Flux job lifecycle states, with numeric values matching the schema's FluxLifecycleState. */
    enum FLUX_LIFECYCLE_STATE
    {
        FLUX_LIFECYCLE_STATE_DEPEND,
        FLUX_LIFECYCLE_STATE_PRIORITY,
        FLUX_LIFECYCLE_STATE_SCHED,
        FLUX_LIFECYCLE_STATE_RUN,
        FLUX_LIFECYCLE_STATE_NEW,
        FLUX_LIFECYCLE_STATE_CLEANUP,
        FLUX_LIFECYCLE_STATE_INACTIVE,
    };

    /** Flux job completion states, with numeric values matching the schema's FluxFinishState. */
    enum FLUX_FINISH_STATE
    {

        FLUX_FINISH_STATE_COMPLETED,
        FLUX_FINISH_STATE_CANCELLED,
        FLUX_FINISH_STATE_FAILED,
        FLUX_FINISH_STATE_TIMEOUT,
    };

    /** Nested resource description with text fields for ranks, child cores, and child GPUs. */
    DECLARE_CAPNP_STRUCT(FluxLifecycleRLiteNode)
    DECLARE_CAPNP_STRING_FIELD(FluxLifecycleRLiteNode, Ranks)
    DECLARE_CAPNP_STRING_FIELD(FluxLifecycleRLiteNode, ChildCores)
    DECLARE_CAPNP_STRING_FIELD(FluxLifecycleRLiteNode, ChildGpus)

    /** Nested Flux error description with type, severity, note, user ID, and wait status fields. */
    DECLARE_CAPNP_STRUCT(FluxError)
    DECLARE_CAPNP_STRING_FIELD(FluxError, Type)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxError, Severity, uint64_t)
    DECLARE_CAPNP_STRING_FIELD(FluxError, Note)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxError, UserId, uint64_t)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxError, WaitStatus, uint64_t)

    /**
     * Typed Flux job lifecycle event with job, resource, timing, and error fields.
     *
     * NodeList is a text list. RLite contains FluxLifecycleRLiteNode elements, and
     * ErrObj is a nested FluxError. Nested accessors borrow the parent event's storage.
     */
    DECLARE_PAYLOAD(FluxLifecycleEventV2)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, Jobid, uint64_t)
    DECLARE_CAPNP_STRING_FIELD(FluxLifecycleEventV2, JobidF58)
    DECLARE_CAPNP_ENUM_FIELD(FluxLifecycleEventV2, State, enum FLUX_LIFECYCLE_STATE)
    DECLARE_CAPNP_ENUM_FIELD(FluxLifecycleEventV2, PrevState, enum FLUX_LIFECYCLE_STATE)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, NSlots, uint64_t)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, NNodes, uint64_t)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, NGpus, uint64_t)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, NCpus, uint64_t)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, Owner, uint64_t)
    DECLARE_CAPNP_STRING_FIELD(FluxLifecycleEventV2, OwnerName)
    DECLARE_CAPNP_STRING_FIELD(FluxLifecycleEventV2, JobName)
    DECLARE_CAPNP_STRING_FIELD(FluxLifecycleEventV2, JobDisplayName)
    DECLARE_CAPNP_STRING_FIELD(FluxLifecycleEventV2, Budget)
    DECLARE_CAPNP_STRING_FIELD(FluxLifecycleEventV2, Queue)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, SubmitTime, uint64_t)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, RequestedWalltime, uint64_t)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, Priority, uint64_t)
    DECLARE_CAPNP_STRING_LIST_FIELD(FluxLifecycleEventV2, NodeList)
    DECLARE_CAPNP_STRUCT_LIST_FIELD(FluxLifecycleEventV2, RLite, FluxLifecycleRLiteNode)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, StartTime, uint64_t)
    DECLARE_CAPNP_ENUM_FIELD(FluxLifecycleEventV2, RcState, enum FLUX_FINISH_STATE)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, FinishTime, uint64_t)
    DECLARE_CAPNP_STRUCT_FIELD(FluxLifecycleEventV2, ErrObj, FluxError)

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus

#include <seanerbus/msg/message.hpp>

/** For testing purposes to check C <-> C++ interaction **/
seanerbus_message_t* seanerbus_message_from_class_message(seanerbus::msg::Message msg);
seanerbus::msg::Message seanerbus_class_message_from_message(seanerbus_message_t* msg);
#endif
#endif // !SEANERBUS_C_MESSAGE_H
