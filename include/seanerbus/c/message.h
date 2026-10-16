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

#define DECLARE_PAYLOAD(payload_name)                                                              \
    typedef struct seanerbus_##payload_name##_reader seanerbus_##payload_name##_reader_t;          \
    typedef struct seanerbus_##payload_name##_builder seanerbus_##payload_name##_builder_t;        \
                                                                                                   \
    SEANERBUS_C_API seanerbus_status_t seanerbus_message_as_##payload_name##_reader(               \
        const seanerbus_message_t* message, seanerbus_##payload_name##_reader_t** payload,         \
        seanerbus_error_t** error);                                                                \
    void seanerbus_##payload_name##_reader_destroy(seanerbus_##payload_name##_reader_t* reader);   \
                                                                                                   \
    SEANERBUS_C_API seanerbus_status_t seanerbus_##payload_name##_builder_create(                  \
        seanerbus_##payload_name##_builder_t** builder, seanerbus_error_t** error);                \
                                                                                                   \
    SEANERBUS_C_API void seanerbus_##payload_name##_builder_destroy(                               \
        seanerbus_##payload_name##_builder_t* builder);                                            \
    SEANERBUS_C_API seanerbus_status_t seanerbus_##payload_name##_builder_to_message(              \
        seanerbus_##payload_name##_builder_t* builder, seanerbus_entity_t* entity,                 \
        seanerbus_message_t** msg, seanerbus_error_t** out_err);

#define DECLARE_CAPNP_PRIMITIVE_FIELD(payload_name, field_name, field_type)                        \
    field_type seanerbus_##payload_name##_get_##field_name(                                        \
        seanerbus_##payload_name##_reader_t* reader);                                              \
    void seanerbus_##payload_name##_set_##field_name(                                              \
        seanerbus_##payload_name##_builder_t* builder, field_type field);
#define DECLARE_CAPNP_STRING_FIELD(payload_name, field_name)                                       \
    bool seanerbus_##payload_name##_has_##field_name(seanerbus_##payload_name##_reader_t* reader); \
    const char* seanerbus_##payload_name##_get_##field_name(                                       \
        seanerbus_##payload_name##_reader_t* reader);                                              \
    void seanerbus_##payload_name##_set_##field_name(                                              \
        seanerbus_##payload_name##_builder_t* builder, const char* field);

#define DECLARE_CAPNP_ENUM_FIELD(payload_name, field_name, enum_type)                              \
    enum_type seanerbus_##payload_name##_get_##field_name(                                         \
        seanerbus_##payload_name##_reader_t* reader);                                              \
    void seanerbus_##payload_name##_set_##field_name(                                              \
        seanerbus_##payload_name##_builder_t* builder, enum_type field);

#define DECLARE_CAPNP_STRUCT_FIELD(payload_name, field_name, capnp_struct_name)                    \
    bool seanerbus_##payload_name##_has_##field_name(seanerbus_##payload_name##_reader_t* reader); \
    seanerbus_status_t seanerbus_##payload_name##_get_##field_name(                                \
        seanerbus_##payload_name##_reader_t* parent,                                               \
        seanerbus_##capnp_struct_name##_reader_t** reader, seanerbus_error_t** out_err);           \
    seanerbus_status_t seanerbus_##payload_name##_get_##field_name##_builder(                      \
        seanerbus_##payload_name##_builder_t* parent,                                              \
        seanerbus_##capnp_struct_name##_builder_t** builder, seanerbus_error_t** out_err);

#define DECLARE_CAPNP_STRUCT(capnp_struct_name)                                                    \
    typedef struct seanerbus_##capnp_struct_name##_reader                                          \
        seanerbus_##capnp_struct_name##_reader_t;                                                  \
    typedef struct seanerbus_##capnp_struct_name##_builder                                         \
        seanerbus_##capnp_struct_name##_builder_t;                                                 \
    seanerbus_status_t seanerbus_##capnp_struct_name##_builder_create(                             \
        seanerbus_##capnp_struct_name##_builder_t** builder, seanerbus_error_t** error);           \
    void seanerbus_##capnp_struct_name##_builder_destroy(                                          \
        seanerbus_##capnp_struct_name##_builder_t* builder);                                       \
    void seanerbus_##capnp_struct_name##_reader_destroy(                                           \
        seanerbus_##capnp_struct_name##_reader_t* reader);

#define DECLARE_CAPNP_STRUCT_LIST_FIELD(payload_name, field_name, capnp_struct_name)               \
    bool seanerbus_##payload_name##_has_##field_name(seanerbus_##payload_name##_reader_t* reader); \
    size_t seanerbus_##payload_name##_##field_name##_size(                                         \
        seanerbus_##payload_name##_reader_t* reader);                                              \
    seanerbus_status_t seanerbus_##payload_name##_get_##field_name(                                \
        seanerbus_##payload_name##_reader_t* parent, size_t idx,                                   \
        seanerbus_##capnp_struct_name##_reader_t** reader, seanerbus_error_t** out_err);           \
    seanerbus_status_t seanerbus_##payload_name##_init_##field_name(                               \
        seanerbus_##payload_name##_builder_t* builder, size_t size, seanerbus_error_t** out_err);  \
    seanerbus_status_t seanerbus_##payload_name##_get_##field_name##_builder(                      \
        seanerbus_##payload_name##_builder_t* parent, size_t idx,                                  \
        seanerbus_##capnp_struct_name##_builder_t** builder, seanerbus_error_t** out_err);

#define DECLARE_CAPNP_STRING_LIST_FIELD(payload_name, field_name)                                  \
    bool seanerbus_##payload_name##_has_##field_name(seanerbus_##payload_name##_reader_t* reader); \
    size_t seanerbus_##payload_name##_##field_name##_size(                                         \
        seanerbus_##payload_name##_reader_t* reader);                                              \
    const char* seanerbus_##payload_name##_get_##field_name(                                       \
        seanerbus_##payload_name##_reader_t* reader, uint64_t idx);                                \
    void seanerbus_##payload_name##_set_##field_name(                                              \
        seanerbus_##payload_name##_builder_t* builder, uint64_t idx, char* field);                 \
    void seanerbus_##payload_name##_init_##field_name(                                             \
        seanerbus_##payload_name##_builder_t* builder, uint64_t size);

    DECLARE_PAYLOAD(TimeValueV1)
    DECLARE_CAPNP_PRIMITIVE_FIELD(TimeValueV1, Time, uint64_t);
    DECLARE_CAPNP_PRIMITIVE_FIELD(TimeValueV1, Value, double);

    DECLARE_PAYLOAD(SetReqV1)
    DECLARE_CAPNP_PRIMITIVE_FIELD(SetReqV1, Value, uint64_t);

    DECLARE_PAYLOAD(ErrorResV1)
    DECLARE_CAPNP_PRIMITIVE_FIELD(ErrorResV1, ErrorCode, uint64_t);
    DECLARE_CAPNP_STRING_FIELD(ErrorResV1, What)

    enum FLUX_LIFECYCLE_STATE
    {
        FLUX_LIFECYCLE_STATE_DEPEND,
        FLUX_LIFECYCLE_STATE_PRIORITY,
        FLUX_LIFECYCLE_STATE_SCHED,
        FLUX_LIFECYCLE_STATE_RUN,
        FLUX_LIFECYCLE_STATE_NEW,
        FLUX_LIFECYCLE_STATE_CLEANUP,
        FLUX_LIFECYCLE_STATE_INACTIVE
    };

    enum FLUX_FINISH_STATE
    {

        FLUX_FINISH_STATE_COMPLETED,
        FLUX_FINISH_STATE_CANCELLED,
        FLUX_FINISH_STATE_FAILED,
        FLUX_FINISH_STATE_TIMEOUT
    };

    DECLARE_CAPNP_STRUCT(FluxLifecycleRLiteNode)
    DECLARE_CAPNP_STRING_FIELD(FluxLifecycleRLiteNode, Ranks)
    DECLARE_CAPNP_STRING_FIELD(FluxLifecycleRLiteNode, ChildCores)
    DECLARE_CAPNP_STRING_FIELD(FluxLifecycleRLiteNode, ChildGpus)

    DECLARE_CAPNP_STRUCT(FluxError)
    DECLARE_CAPNP_STRING_FIELD(FluxError, Type)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxError, Severity, uint64_t)
    DECLARE_CAPNP_STRING_FIELD(FluxError, Note)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxError, UserId, uint64_t)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxError, WaitStatus, uint64_t)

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
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, StartTime, uint64_t);
    DECLARE_CAPNP_ENUM_FIELD(FluxLifecycleEventV2, RcState, enum FLUX_FINISH_STATE)
    DECLARE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, FinishTime, uint64_t)
    DECLARE_CAPNP_STRUCT_FIELD(FluxLifecycleEventV2, ErrObj, FluxError)

#ifdef __cplusplus
}
#endif
#endif // !SEANERBUS_C_MESSAGE_H
