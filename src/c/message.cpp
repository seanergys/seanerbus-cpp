// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include "seanerbus/c/message.h"

#include <memory>
#include <utility>
#include <vector>

#include <cstddef>
#include <cstring>

#include "internal.hpp"
#include "seanerbus/msg/message.hpp"

#define DEFINE_PAYLOAD(payload_name)                                                               \
    struct seanerbus_##payload_name##_reader                                                       \
    {                                                                                              \
        seanerbus_##payload_name##_reader(seanerbus::msg::MessageReader<payload_name>&& rd)        \
        : rd(std::move(rd))                                                                        \
        {                                                                                          \
        }                                                                                          \
        seanerbus::msg::MessageReader<payload_name> rd;                                            \
    };                                                                                             \
    seanerbus_status_t seanerbus_message_as_##payload_name##_reader(                               \
        const seanerbus_message_t* message, seanerbus_##payload_name##_reader_t** payload,         \
        seanerbus_error_t** error)                                                                 \
    {                                                                                              \
        std::unique_ptr<seanerbus_error_t> err;                                                    \
        try                                                                                        \
        {                                                                                          \
            std::unique_ptr<struct seanerbus_##payload_name##_reader> res;                         \
            res = std::make_unique<struct seanerbus_##payload_name##_reader>(                      \
                std::move(seanerbus::msg::MessageReader<payload_name>::from_msg(message->inner)    \
                              .unwrap_ok()));                                                      \
            *payload = res.release();                                                              \
            return SEANERBUS_STATUS_OK;                                                            \
        }                                                                                          \
        catch (std::exception & e)                                                                 \
        {                                                                                          \
            err = std::make_unique<seanerbus_error_t>(                                             \
                seanerbus_error_t{ seanerbus::Error(e.what()) });                                  \
            *error = err.release();                                                                \
            return SEANERBUS_STATUS_EXCEPTION;                                                     \
        }                                                                                          \
    }                                                                                              \
    void seanerbus_##payload_name##_reader_destroy(seanerbus_##payload_name##_reader_t* reader)    \
    {                                                                                              \
        std::unique_ptr<seanerbus_##payload_name##_reader_t> rd(reader);                           \
    }                                                                                              \
    struct seanerbus_##payload_name##_builder                                                      \
    {                                                                                              \
        seanerbus::msg::MessageBuilder<payload_name> bd;                                           \
    };                                                                                             \
    seanerbus_status_t seanerbus_##payload_name##_builder_create(                                  \
        seanerbus_##payload_name##_builder_t** payload, seanerbus_error_t** error)                 \
    {                                                                                              \
        std::unique_ptr<seanerbus_error_t> err;                                                    \
        try                                                                                        \
        {                                                                                          \
            std::unique_ptr<struct seanerbus_##payload_name##_builder> res;                        \
            res = std::make_unique<struct seanerbus_##payload_name##_builder>();                   \
            *payload = res.release();                                                              \
            return SEANERBUS_STATUS_OK;                                                            \
        }                                                                                          \
        catch (std::exception & e)                                                                 \
        {                                                                                          \
            err = std::make_unique<seanerbus_error_t>(                                             \
                seanerbus_error_t{ seanerbus::Error(e.what()) });                                  \
            *error = err.release();                                                                \
            return SEANERBUS_STATUS_EXCEPTION;                                                     \
        }                                                                                          \
    }                                                                                              \
    void seanerbus_##payload_name##_builder_destroy(seanerbus_##payload_name##_builder_t* builder) \
    {                                                                                              \
        std::unique_ptr<seanerbus_##payload_name##_builder_t> bd(builder);                         \
    }                                                                                              \
    seanerbus_status_t seanerbus_##payload_name##_builder_to_message(                              \
        seanerbus_##payload_name##_builder_t* builder, seanerbus_entity_t* entity,                 \
        seanerbus_message_t** msg, seanerbus_error_t** out_err)                                    \
    {                                                                                              \
        try                                                                                        \
        {                                                                                          \
            auto msg_ptr = std::make_unique<seanerbus_message_t>(                                  \
                seanerbus_message_t{ builder->bd.to_message(entity->inner) });                     \
            *msg = msg_ptr.release();                                                              \
            return SEANERBUS_STATUS_OK;                                                            \
        }                                                                                          \
        catch (std::exception & e)                                                                 \
        {                                                                                          \
            auto err = std::make_unique<seanerbus_error_t>(                                        \
                seanerbus_error_t{ seanerbus::Error(e.what()) });                                  \
            *out_err = err.release();                                                              \
            return SEANERBUS_STATUS_EXCEPTION;                                                     \
        }                                                                                          \
    }

#define DEFINE_CAPNP_PRIMITIVE_FIELD(payload_name, field_name, field_type)                         \
    field_type seanerbus_##payload_name##_get_##field_name(                                        \
        seanerbus_##payload_name##_reader_t* reader)                                               \
    {                                                                                              \
        return reader->rd.reader().get##field_name();                                              \
    }                                                                                              \
    void seanerbus_##payload_name##_set_##field_name(                                              \
        seanerbus_##payload_name##_builder_t* builder, field_type field)                           \
    {                                                                                              \
        builder->bd.builder().set##field_name(field);                                              \
    }

#define DEFINE_CAPNP_STRING_FIELD(payload_name, field_name)                                        \
    bool seanerbus_##payload_name##_has_##field_name(seanerbus_##payload_name##_reader_t* reader)  \
    {                                                                                              \
        return reader->rd.reader().has##field_name();                                              \
    }                                                                                              \
    const char* seanerbus_##payload_name##_get_##field_name(                                       \
        seanerbus_##payload_name##_reader_t* reader)                                               \
    {                                                                                              \
        return reader->rd.reader().get##field_name().cStr();                                       \
    }                                                                                              \
    void seanerbus_##payload_name##_set_##field_name(                                              \
        seanerbus_##payload_name##_builder_t* builder, const char* field)                          \
    {                                                                                              \
        builder->bd.builder().set##field_name(field);                                              \
    }

#define DEFINE_CAPNP_STRING_LIST_FIELD(payload_name, field_name)                                   \
    bool seanerbus_##payload_name##_has_##field_name(seanerbus_##payload_name##_reader_t* reader)  \
    {                                                                                              \
        return reader->rd.reader().has##field_name();                                              \
    }                                                                                              \
    const char* seanerbus_##payload_name##_get_##field_name(                                       \
        seanerbus_##payload_name##_reader_t* reader, uint64_t idx)                                 \
    {                                                                                              \
        return reader->rd.reader().get##field_name()[idx].cStr();                                  \
    }                                                                                              \
    size_t seanerbus_##payload_name##_##field_name##_size(                                         \
        seanerbus_##payload_name##_reader_t* reader)                                               \
    {                                                                                              \
        return reader->rd.reader().get##field_name().size();                                       \
    }                                                                                              \
    void seanerbus_##payload_name##_set_##field_name(                                              \
        seanerbus_##payload_name##_builder_t* builder, uint64_t idx, const char* field)            \
    {                                                                                              \
        builder->bd.builder().get##field_name().set(idx, std::string(field));                      \
    }                                                                                              \
    void seanerbus_##payload_name##_init_##field_name(                                             \
        seanerbus_##payload_name##_builder_t* builder, uint64_t size)                              \
    {                                                                                              \
        builder->bd.builder().init##field_name(size);                                              \
    }

#define DEFINE_CAPNP_ENUM_FIELD(payload_name, field_name, enum_type, cpp_enum_type)                \
    enum_type seanerbus_##payload_name##_get_##field_name(                                         \
        seanerbus_##payload_name##_reader_t* reader)                                               \
    {                                                                                              \
        return static_cast<enum_type>(reader->rd.reader().get##field_name());                      \
    }                                                                                              \
    void seanerbus_##payload_name##_set_##field_name(                                              \
        seanerbus_##payload_name##_builder_t* builder, enum_type field)                            \
    {                                                                                              \
        builder->bd.builder().set##field_name(static_cast<cpp_enum_type>(field));                  \
    }

#define DEFINE_CAPNP_STRUCT(capnp_struct_name)                                                     \
    struct seanerbus_##capnp_struct_name##_reader                                                  \
    {                                                                                              \
        seanerbus_##capnp_struct_name##_reader(                                                    \
            seanerbus::msg::CapnpReader<capnp_struct_name>&& rd)                                   \
        : rd(std::move(rd))                                                                        \
        {                                                                                          \
        }                                                                                          \
        seanerbus::msg::CapnpReader<capnp_struct_name> rd;                                         \
    };                                                                                             \
    struct seanerbus_##capnp_struct_name##_builder                                                 \
    {                                                                                              \
        seanerbus_##capnp_struct_name##_builder(capnp_struct_name::Builder&& builder)              \
        : bd(std::move(builder))                                                                   \
        {                                                                                          \
        }                                                                                          \
        seanerbus_##capnp_struct_name##_builder()                                                  \
        {                                                                                          \
        }                                                                                          \
        seanerbus::msg::CapnpBuilder<capnp_struct_name> bd;                                        \
    };                                                                                             \
    seanerbus_status_t seanerbus_##capnp_struct_name##_builder_create(                             \
        seanerbus_##capnp_struct_name##_builder_t** builder, seanerbus_error_t** error)            \
    {                                                                                              \
        std::unique_ptr<seanerbus_error_t> err;                                                    \
        try                                                                                        \
        {                                                                                          \
            std::unique_ptr<struct seanerbus_##capnp_struct_name##_builder> res;                   \
            res = std::make_unique<struct seanerbus_##capnp_struct_name##_builder>();              \
            *builder = res.release();                                                              \
            return SEANERBUS_STATUS_OK;                                                            \
        }                                                                                          \
        catch (std::exception & e)                                                                 \
        {                                                                                          \
            err = std::make_unique<seanerbus_error_t>(                                             \
                seanerbus_error_t{ seanerbus::Error(e.what()) });                                  \
            *error = err.release();                                                                \
            return SEANERBUS_STATUS_EXCEPTION;                                                     \
        }                                                                                          \
    }                                                                                              \
    void seanerbus_##capnp_struct_name##_builder_destroy(                                          \
        seanerbus_##capnp_struct_name##_builder_t* builder)                                        \
    {                                                                                              \
        std::unique_ptr<seanerbus_##capnp_struct_name##_builder_t> bd(builder);                    \
    }                                                                                              \
    void seanerbus_##capnp_struct_name##_reader_destroy(                                           \
        seanerbus_##capnp_struct_name##_reader_t* reader)                                          \
    {                                                                                              \
        std::unique_ptr<seanerbus_##capnp_struct_name##_reader_t> rd(reader);                      \
    }

#define DEFINE_CAPNP_STRUCT_FIELD(payload_name, field_name, capnp_struct_name)                     \
    seanerbus_status_t seanerbus_##payload_name##_get_##field_name(                                \
        seanerbus_##payload_name##_reader_t* parent,                                               \
        seanerbus_##capnp_struct_name##_reader_t** reader, seanerbus_error_t** out_err)            \
    {                                                                                              \
        std::unique_ptr<seanerbus_error_t> err;                                                    \
        try                                                                                        \
        {                                                                                          \
            std::unique_ptr<struct seanerbus_##capnp_struct_name##_reader> res;                    \
            res = std::make_unique<struct seanerbus_##capnp_struct_name##_reader>(                 \
                parent->rd.reader().get##field_name());                                            \
            *reader = res.release();                                                               \
            return SEANERBUS_STATUS_OK;                                                            \
        }                                                                                          \
        catch (std::exception & e)                                                                 \
        {                                                                                          \
            err = std::make_unique<seanerbus_error_t>(                                             \
                seanerbus_error_t{ seanerbus::Error(e.what()) });                                  \
            *out_err = err.release();                                                              \
            return SEANERBUS_STATUS_EXCEPTION;                                                     \
        }                                                                                          \
    }                                                                                              \
    bool seanerbus_##payload_name##_has_##field_name(seanerbus_##payload_name##_reader_t* reader)  \
    {                                                                                              \
        return reader->rd.reader().has##field_name();                                              \
    }                                                                                              \
    seanerbus_status_t seanerbus_##payload_name##_get_##field_name##_builder(                      \
        seanerbus_##payload_name##_builder_t* parent,                                              \
        seanerbus_##capnp_struct_name##_builder_t** builder, seanerbus_error_t** out_err)          \
    {                                                                                              \
        std::unique_ptr<seanerbus_error_t> err;                                                    \
        try                                                                                        \
        {                                                                                          \
            std::unique_ptr<struct seanerbus_##capnp_struct_name##_builder> res;                   \
            res = std::make_unique<struct seanerbus_##capnp_struct_name##_builder>(                \
                parent->bd.builder().get##field_name());                                           \
            *builder = res.release();                                                              \
            return SEANERBUS_STATUS_OK;                                                            \
        }                                                                                          \
        catch (std::exception & e)                                                                 \
        {                                                                                          \
            err = std::make_unique<seanerbus_error_t>(                                             \
                seanerbus_error_t{ seanerbus::Error(e.what()) });                                  \
            *out_err = err.release();                                                              \
            return SEANERBUS_STATUS_EXCEPTION;                                                     \
        }                                                                                          \
    }

#define DEFINE_CAPNP_STRUCT_LIST_FIELD(payload_name, field_name, capnp_struct_name)                \
    bool seanerbus_##payload_name##_has_##field_name(seanerbus_##payload_name##_reader_t* reader)  \
    {                                                                                              \
        return reader->rd.reader().has##field_name();                                              \
    }                                                                                              \
    size_t seanerbus_##payload_name##_##field_name##_size(                                         \
        seanerbus_##payload_name##_reader_t* reader)                                               \
    {                                                                                              \
        return reader->rd.reader().get##field_name().size();                                       \
    }                                                                                              \
    seanerbus_status_t seanerbus_##payload_name##_get_##field_name(                                \
        seanerbus_##payload_name##_reader_t* parent, size_t idx,                                   \
        seanerbus_##capnp_struct_name##_reader_t** reader, seanerbus_error_t** out_err)            \
    {                                                                                              \
        std::unique_ptr<seanerbus_error_t> err;                                                    \
        try                                                                                        \
        {                                                                                          \
            std::unique_ptr<struct seanerbus_##capnp_struct_name##_reader> res;                    \
            res = std::make_unique<struct seanerbus_##capnp_struct_name##_reader>(                 \
                parent->rd.reader().get##field_name()[idx]);                                       \
            *reader = res.release();                                                               \
            return SEANERBUS_STATUS_OK;                                                            \
        }                                                                                          \
        catch (std::exception & e)                                                                 \
        {                                                                                          \
            err = std::make_unique<seanerbus_error_t>(                                             \
                seanerbus_error_t{ seanerbus::Error(e.what()) });                                  \
            *out_err = err.release();                                                              \
            return SEANERBUS_STATUS_EXCEPTION;                                                     \
        }                                                                                          \
    }                                                                                              \
    seanerbus_status_t seanerbus_##payload_name##_init_##field_name(                               \
        seanerbus_##payload_name##_builder_t* builder, size_t size, seanerbus_error_t** out_err)   \
    {                                                                                              \
        try                                                                                        \
        {                                                                                          \
            builder->bd.builder().init##field_name(size);                                          \
            return SEANERBUS_STATUS_OK;                                                            \
        }                                                                                          \
        catch (std::exception & e)                                                                 \
        {                                                                                          \
            auto err = std::make_unique<seanerbus_error_t>(                                        \
                seanerbus_error_t{ seanerbus::Error(e.what()) });                                  \
            *out_err = err.release();                                                              \
            return SEANERBUS_STATUS_EXCEPTION;                                                     \
        }                                                                                          \
    }                                                                                              \
    seanerbus_status_t seanerbus_##payload_name##_get_##field_name##_builder(                      \
        seanerbus_##payload_name##_builder_t* parent, size_t idx,                                  \
        seanerbus_##capnp_struct_name##_builder_t** builder, seanerbus_error_t** out_err)          \
    {                                                                                              \
        try                                                                                        \
        {                                                                                          \
            auto bd = std::make_unique<seanerbus_##capnp_struct_name##_builder_t>(                 \
                parent->bd.builder().get##field_name()[idx]);                                      \
            *builder = bd.release();                                                               \
            return SEANERBUS_STATUS_OK;                                                            \
        }                                                                                          \
        catch (std::exception & e)                                                                 \
        {                                                                                          \
            auto err = std::make_unique<seanerbus_error_t>(                                        \
                seanerbus_error_t{ seanerbus::Error(e.what()) });                                  \
            *out_err = err.release();                                                              \
            return SEANERBUS_STATUS_EXCEPTION;                                                     \
        }                                                                                          \
    }

DEFINE_PAYLOAD(TimeValueV1)
DEFINE_CAPNP_PRIMITIVE_FIELD(TimeValueV1, Time, uint64_t);
DEFINE_CAPNP_PRIMITIVE_FIELD(TimeValueV1, Value, double);

DEFINE_PAYLOAD(GetReqV1)

DEFINE_PAYLOAD(SetReqV1)
DEFINE_CAPNP_PRIMITIVE_FIELD(SetReqV1, Value, uint64_t);

DEFINE_PAYLOAD(GetResV1)
DEFINE_CAPNP_PRIMITIVE_FIELD(GetResV1, Value, uint64_t);
DEFINE_CAPNP_PRIMITIVE_FIELD(GetResV1, Time, uint64_t);

DEFINE_PAYLOAD(ErrorResV1)
DEFINE_CAPNP_PRIMITIVE_FIELD(ErrorResV1, ErrorCode, uint64_t);
DEFINE_CAPNP_STRING_FIELD(ErrorResV1, What)

DEFINE_CAPNP_STRUCT(FluxLifecycleRLiteNode)
DEFINE_CAPNP_STRING_FIELD(FluxLifecycleRLiteNode, Ranks);
DEFINE_CAPNP_STRING_FIELD(FluxLifecycleRLiteNode, ChildCores);
DEFINE_CAPNP_STRING_FIELD(FluxLifecycleRLiteNode, ChildGpus);

DEFINE_CAPNP_STRUCT(FluxError)
DEFINE_CAPNP_STRING_FIELD(FluxError, Type)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxError, Severity, uint64_t)
DEFINE_CAPNP_STRING_FIELD(FluxError, Note)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxError, UserId, uint64_t)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxError, WaitStatus, uint64_t)

DEFINE_PAYLOAD(FluxLifecycleEventV2)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, Jobid, uint64_t)
DEFINE_CAPNP_STRING_FIELD(FluxLifecycleEventV2, JobidF58)
DEFINE_CAPNP_ENUM_FIELD(FluxLifecycleEventV2, State, enum FLUX_LIFECYCLE_STATE, FluxLifecycleState)
DEFINE_CAPNP_ENUM_FIELD(FluxLifecycleEventV2, PrevState, enum FLUX_LIFECYCLE_STATE,
                        FluxLifecycleState)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, NSlots, uint64_t)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, NNodes, uint64_t)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, NGpus, uint64_t)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, NCpus, uint64_t)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, Owner, uint64_t)
DEFINE_CAPNP_STRING_FIELD(FluxLifecycleEventV2, OwnerName)
DEFINE_CAPNP_STRING_FIELD(FluxLifecycleEventV2, JobName)
DEFINE_CAPNP_STRING_FIELD(FluxLifecycleEventV2, JobDisplayName)
DEFINE_CAPNP_STRING_FIELD(FluxLifecycleEventV2, Budget)
DEFINE_CAPNP_STRING_FIELD(FluxLifecycleEventV2, Queue)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, SubmitTime, uint64_t)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, RequestedWalltime, uint64_t)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, Priority, uint64_t)
DEFINE_CAPNP_STRING_LIST_FIELD(FluxLifecycleEventV2, NodeList)
DEFINE_CAPNP_STRUCT_LIST_FIELD(FluxLifecycleEventV2, RLite, FluxLifecycleRLiteNode)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, StartTime, uint64_t)
DEFINE_CAPNP_ENUM_FIELD(FluxLifecycleEventV2, RcState, enum FLUX_FINISH_STATE, FluxFinishState)
DEFINE_CAPNP_PRIMITIVE_FIELD(FluxLifecycleEventV2, FinishTime, uint64_t)
DEFINE_CAPNP_STRUCT_FIELD(FluxLifecycleEventV2, ErrObj, FluxError)

seanerbus_status_t seanerbus_message_create(const seanerbus_entity_t* entity, uint64_t payload_type,
                                            seanerbus_byte_view_t payload, uint64_t matching_id,
                                            seanerbus_message_t** out_message,
                                            seanerbus_error_t** out_error)
{
    if (entity == nullptr || out_message == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    if (payload.data == nullptr && payload.size != 0)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        std::vector<std::byte> payload_bytes;
        if (payload.size > 0)
        {
            const auto* payload_data = static_cast<const std::byte*>(payload.data);
            payload_bytes = std::vector<std::byte>(payload_data, payload_data + payload.size);
        }

        auto message = std::make_unique<seanerbus_message_t>(seanerbus_message_t{
            seanerbus::msg::Message(entity->inner, payload_type, payload_bytes, matching_id),
        });
        *out_message = message.release();
    });
}

void seanerbus_message_destroy(seanerbus_message_t* message)
{
    const std::unique_ptr<seanerbus_message_t> owned_message{ message };
}

seanerbus_status_t seanerbus_message_clone(const seanerbus_message_t* message,
                                           seanerbus_message_t** out_message,
                                           seanerbus_error_t** out_error)
{
    if (message == nullptr || out_message == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto clone = std::make_unique<seanerbus_message_t>(seanerbus_message_t{ message->inner });
        *out_message = clone.release();
    });
}

seanerbus_status_t seanerbus_message_get_entity(const seanerbus_message_t* message,
                                                seanerbus_entity_t** out_entity,
                                                seanerbus_error_t** out_error)
{
    if (message == nullptr || out_entity == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto entity =
            std::make_unique<seanerbus_entity_t>(seanerbus_entity_t{ message->inner.entity() });
        *out_entity = entity.release();
    });
}

seanerbus_status_t seanerbus_message_get_matching_id(const seanerbus_message_t* message,
                                                     uint64_t* out_matching_id,
                                                     seanerbus_error_t** out_error)
{
    if (message == nullptr || out_matching_id == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] { *out_matching_id = message->inner.matching_id(); });
}

seanerbus_status_t seanerbus_message_is_user_defined_payload(const seanerbus_message_t* message,
                                                             bool* out_is_user_defined,
                                                             seanerbus_error_t** out_error)
{
    if (message == nullptr || out_is_user_defined == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error,
                               [&] { *out_is_user_defined = message->inner.is_user_defined(); });
}

seanerbus_status_t seanerbus_message_get_payload_type(const seanerbus_message_t* message,
                                                      uint64_t* out_payload_type,
                                                      seanerbus_error_t** out_error)
{
    if (message == nullptr || out_payload_type == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error,
                               [&] { *out_payload_type = message->inner.payload_type_as_int(); });
}

seanerbus_status_t seanerbus_message_get_payload_type_as_string(const seanerbus_message_t* message,
                                                                char* buffer, size_t buffer_size,
                                                                size_t* out_size,
                                                                seanerbus_error_t** out_error)
{
    if (message == nullptr || out_size == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        auto payload_type_str = message->inner.payload_type_to_str();
        auto payload_type_str_size = payload_type_str.size() + 1; // +1 for null terminator
        *out_size = payload_type_str_size;

        if (buffer != nullptr && buffer_size >= payload_type_str_size)
        {
            std::memcpy(buffer, payload_type_str.c_str(), payload_type_str_size);
        }
    });
}

seanerbus_status_t seanerbus_message_get_payload(const seanerbus_message_t* message,
                                                 seanerbus_byte_view_t* out_payload,
                                                 seanerbus_error_t** out_error)
{
    if (message == nullptr || out_payload == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        const auto& payload_bytes = message->inner.payload();
        *out_payload = seanerbus_byte_view_from_data(payload_bytes.data(), payload_bytes.size());
    });
}

seanerbus_message_t* seanerbus_message_from_class_message(seanerbus::msg::Message msg)
{
    return std::make_unique<struct seanerbus_message>(seanerbus_message{ std::move(msg) })
        .release();
}

seanerbus::msg::Message seanerbus_class_message_from_message(seanerbus_message_t* msg)
{
    return msg->inner;
}
