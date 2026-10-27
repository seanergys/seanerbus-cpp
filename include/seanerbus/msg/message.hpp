// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once
#include <seanerbus/helpers/noexcept.hpp>

#include <iostream>
#include <memory>
#include <random>

#include <cstdint>

#include <capnp/serialize.h>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include <seanerbus/msg/msg.capnp.h>

namespace seanerbus::msg
{

/**
 * A UUID, per RFC9562
 */
struct Uuid
{
    uint64_t upper;
    uint64_t lower;

    /**
     * Create a uuid from two 64-bit integers
     *
     * @param upper The upper 64 bit of the UUID
     * @param lower The lower 64 bit of the UUID
     */
    Uuid(uint64_t upper, uint64_t lower) : upper(upper), lower(lower)
    {
    }

    /**
     * Creates a new random UUID
     */
    Uuid()
    {
        std::mt19937_64 my_rng(std::random_device{}());
        upper = my_rng();
        lower = my_rng();
    }

    /**
     * Create a uuid from a formatted string
     *
     * This string has to have the format:
     *   ec80dfdd-3f7e-44c4-ab59-7347195a27a5
     *
     * @param s The string to convert from
     */
    explicit Uuid(std::string_view s)
    {
        // expects format: xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx (32 hex digits + 4 dashes)
        if (s.size() != 36 || s[8] != '-' || s[13] != '-' || s[18] != '-' || s[23] != '-')
        {
            throw std::invalid_argument("invalid UUID string");
        }

        // upper = time_low (32) + time_mid (16) + time_hi (16)
        upper = (parse_hex(s.substr(0, 8)) << 32) | (parse_hex(s.substr(9, 4)) << 16) |
                parse_hex(s.substr(14, 4));

        // lower = clock_seq (16) + node (48)
        lower = (parse_hex(s.substr(19, 4)) << 48) | parse_hex(s.substr(24, 12));
    }

    /**
     * Convert UUID to string
     */
    std::string as_string() const
    {
        return fmt::format("{:08x}-{:04x}-{:04x}-{:04x}-{:012x}", upper >> 32,
                           (upper >> 16) & 0xffff, upper & 0xffff, lower >> 48,
                           lower & 0x0000'ffff'ffff'ffff);
    }

    friend std::ostream& operator<<(std::ostream& lhs, const Uuid& rhs)
    {
        return lhs << rhs.as_string();
    }

    friend bool operator<(const Uuid& lhs, const Uuid& rhs)
    {
        if (lhs.upper == rhs.upper)
        {
            return lhs.lower < rhs.lower;
        }

        return lhs.upper < rhs.upper;
    }

    friend bool operator==(const Uuid& lhs, const Uuid& rhs)
    {
        return lhs.lower == rhs.lower && lhs.upper == rhs.upper;
    }

private:
    static uint64_t parse_hex(std::string_view part)
    {
        uint64_t val = 0;
        for (const char c : part)
        {
            val <<= 4;
            if (c >= '0' && c <= '9')
            {
                val |= c - '0';
            }
            else if (c >= 'a' && c <= 'f')
            {
                val |= c - 'a' + 10;
            }
            else if (c >= 'A' && c <= 'F')
            {
                val |= c - 'A' + 10;
            }
            else
            {
                throw std::invalid_argument("invalid UUID character");
            }
        }
        return val;
    }
};

/**
 * A SeanerBUS entity.
 *
 * SeanerBUS entities are currently all UUIDv4s:
 */
struct Entity
{
    /**
     * Creates a new, random entity
     */
    Entity() = default;

    /**
     * Create an entity from the given UUID
     *
     * @param u The UUID
     */
    explicit Entity(Uuid u) : u_(u)
    {
    }

    /**
     * Creates an entity from the given string
     *
     * @param entity_str The entity string to convert
     */
    explicit Entity(std::string& entity_str) : u_(entity_str)
    {
    }

    /**
     * Creates an entity from a pair of 64-bit integers (upper, lower)
     */
    explicit Entity(uint64_t upper, uint64_t lower) : u_(Uuid(upper, lower))
    {
    }

    /**
     * Fills the Cap'n'Proto Entity schema with this entity.
     */
    void to_capnp(::Entity::Builder& bd) const
    {
        bd.setLower(u_.lower);
        bd.setUpper(u_.upper);
    }

    /**
     * Formats the entity as a string, e.g.: "9bd85cd0-ffc0-4af8-a857-939ec98a3048"
     */
    std::string as_string() const
    {
        return u_.as_string();
    }

    /**
     * Returns the entity "00000000-0000-0000-0000-0000010ca105"
     *
     * For bootstrapping reasons, the locator/naming service is the ONLY component that
     * can have a pre-defined entity.
     */
    static Entity locator()
    {
        return Entity{ 0, 0x10ca105 };
    }

    Uuid u_;

    friend bool operator<(const Entity& lhs, const Entity& rhs)
    {
        return lhs.u_ < rhs.u_;
    }

    friend bool operator==(const Entity& lhs, const Entity& rhs)
    {
        return lhs.u_ == rhs.u_;
    }
};

class Message
{
public:
    Message(Entity entity, uint64_t payload_type, std::vector<std::byte> payload,
            uint64_t matching_id = 0)
    : payload_type_(payload_type), payload_(std::move(payload)), entity_(entity)

    {
        if (matching_id == 0)
        {
            std::random_device dev;
            std::mt19937_64 rng(dev());
            matching_id_ = rng();
        }
        else
        {
            matching_id_ = matching_id;
        }
    }

    Message(const Message& other) = default;
    Message& operator=(const Message& other) = default;
    Message(Message&& other) = default;
    Message& operator=(Message&& other) = default;

    ~Message() = default;

    /**
     * Returns the entity of the Message
     */
    const Entity& entity() const
    {
        return entity_;
    }

    /**
     * Returns the matching id of the Message.
     *
     * For req/res messages. A response belongs to the request
     * with the same matching_id.
     */
    uint64_t matching_id() const
    {
        return matching_id_;
    }

    /**
     * Check if the Message contains a user-defined payload.
     */
    bool is_user_defined() const
    {
        return payload_type_ >= (1ULL << 63);
    }

    /**
     * Returns the SeanerBUS Message Standard Message Type of the Message.
     * This only works if payload_type_ is a defined MessageType
     */
    ::MessageTypes payload_type() const
    {
        return static_cast<::MessageTypes>(payload_type_);
    }

    /**
     * Returns the message type of the Message as an integer.
     */
    uint64_t payload_type_as_int() const
    {
        return payload_type_;
    }

    /**
     * Converts the SeanerBUS Message Standard Message Type of this Message into a string.
     *
     * e.g. 0 -> "TimeValueV1"
     */
    std::string payload_type_to_str() const
    {

        if (payload_type_ >= 1ULL << 63)
        {
            return fmt::format("user-defined payload ({})", payload_type_);
        }
        switch (static_cast<MessageTypes>(payload_type_))
        {
        case MessageTypes::TIME_VALUE_V1:
            return "TimeValueV1";
        case MessageTypes::FLUX_LIFECYCLE_EVENT_V1:
            return "FluxLifecycleEventV1";
        case MessageTypes::HELLO_WORLD_REQ_V1:
            return "HelloWorldReqV1";
        case MessageTypes::HELLO_WORLD_RES_V1:
            return "HelloWorldResV1";
        case MessageTypes::HISTORY_REQ_V1:
            return "HistoryReqV1";
        case MessageTypes::HISTORY_RES_V1:
            return "HistoryResV1";
        case MessageTypes::REGISTER_RESOLVE_REQ_V1:
            return "RegisterResolveReqV1";
        case MessageTypes::REGISTER_RESOLVE_RES_V1:
            return "RegisterResolveResV1";
        case MessageTypes::RESOLVE_REQ_V1:
            return "ResolveReqV1";
        case MessageTypes::RESOLVE_RES_V1:
            return "ResolveResV1";
        case MessageTypes::UNREGISTER_RESOLVE_REQ_V1:
            return "UnregisterResolveReqV1";
        case MessageTypes::UNREGISTER_RESOLVE_RES_V1:
            return "UnregisterResolveResV1";
        case MessageTypes::VECTOR_REQ_V1:
            return "VectorReqV1";
        case MessageTypes::VECTOR_RES_V1:
            return "VectorResV1";
        case MessageTypes::REVERSE_RESOLVE_REQ_V1:
            return "ReverseResolveReqV1";
        case MessageTypes::REVERSE_RESOLVE_RES_V1:
            return "ReverseResolveResV1";
        case MessageTypes::ERROR_RES_V1:
            return "ErrorResV1";
        case MessageTypes::GET_REQ_V1:
            return "GetRegV1";
        case MessageTypes::GET_RES_V1:
            return "GetResV1";
        case MessageTypes::SET_REQ_V1:
            return "SetReqV1";
        default:
            return fmt::format("Unknown payload type ({})", payload_type_);
        }
    }

    /**
     * Returns the payload of the message.
     */
    const std::vector<std::byte>& payload() const
    {
        return payload_;
    }

private:
    uint64_t payload_type_;
    std::vector<std::byte> payload_;
    uint64_t matching_id_;
    Entity entity_;
};

/**
 * Builder for a Cap'n Proto struct with owned or borrowed storage.
 *
 * Default construction creates an independent root struct. Construction from an
 * existing builder borrows its message storage and modifies that struct in place.
 * Unlike MessageBuilder, this wrapper does not require T::TYPE or serialize a
 * SeanerBUS message.
 *
 * @tparam T Generated Cap'n Proto struct type.
 */
template <class T>
class CapnpBuilder
{
public:
    /**
     * Creates a root struct with schema-default field values in owned storage.
     */
    CapnpBuilder() : bld_(malloc_msg_.initRoot<T>())
    {
    }

    /**
     * Wraps an existing struct builder without copying its data.
     *
     * @param bld Builder whose backing message must outlive this wrapper.
     * Moving the builder does not transfer ownership of its backing storage.
     */
    CapnpBuilder(typename T::Builder&& bld) : bld_(std::move(bld))
    {
    }

    /**
     * Returns the underlying struct builder for in-place field updates.
     *
     * @return A reference valid while this wrapper and its backing storage remain alive.
     */
    typename T::Builder& builder()
    {
        return bld_;
    }

private:
    capnp::MallocMessageBuilder malloc_msg_;
    typename T::Builder bld_;
};

/**
 * MessageBuilder template class.
 *
 * This is used for encoding Cap'n'Proto standardised payloads.
 *
 * This is essentially a thin wrapper around the Cap'n'Proto message generation types
 * that enforces certain requirements from the MessageType T.
 */
template <class T>
class MessageBuilder
{
public:
    /**
     * Creates a new message builder.
     */
    MessageBuilder() : bld_(malloc_msg_.initRoot<T>())
    {
    }

    /**
     * Returns the underlying Cap'n'Proto Builder class for that Standardized Message schema.
     *
     * With this class, the underlying fields of the message can be set.
     */
    typename T::Builder& builder()
    {
        return bld_;
    }

    /**
     * Encodes the content of the MessageBuilder as a SeanerBUS message
     *
     * @param entity The entity of the resulting message.
     */
    msg::Message to_message(msg::Entity entity)
    {
        auto res = capnp::messageToFlatArray(malloc_msg_);
        std::vector<std::byte> payload;
        payload.resize(res.size() * sizeof(capnp::word));

        memcpy(payload.data(), reinterpret_cast<const std::byte*>(res.begin()),
               res.size() * sizeof(capnp::word));
        return { entity, static_cast<uint64_t>(T::TYPE), payload };
    }

private:
    capnp::MallocMessageBuilder malloc_msg_;
    typename T::Builder bld_;
};

/**
 * Move-only reader wrapper over an existing Cap'n Proto struct.
 *
 * The wrapper borrows the source message's storage. It does not copy data, decode
 * a SeanerBUS message, or check a payload type identifier.
 *
 * @tparam T Generated Cap'n Proto struct type.
 */
template <class T>
class CapnpReader
{
public:
    /**
     * Wraps an existing struct reader without copying its data.
     *
     * @param rd Reader whose backing message must outlive this wrapper and any
     * readers or strings obtained through it.
     */
    CapnpReader(typename T::Reader&& rd) : rd_(std::move(rd))
    {
    }

    CapnpReader(const CapnpReader<T>&) = delete;
    /** Moves the reader view without taking ownership of its backing storage. */
    CapnpReader(CapnpReader<T>&&) = default;

    CapnpReader& operator=(const CapnpReader<T>&) = delete;
    /** Replaces this reader view without taking ownership of the source's backing storage. */
    CapnpReader& operator=(CapnpReader&&) = default;

    ~CapnpReader() noexcept = default;

    /**
     * Returns a copy of the underlying struct reader.
     *
     * @return A reader that borrows the same backing storage as this wrapper.
     */
    typename T::Reader reader()
    {
        return rd_;
    }

    /** Struct reader view. Does not own the underlying message storage. */
    typename T::Reader rd_;
};

/**
 * template class for reading in Cap'n'Proto standardized payloads.
 *
 * This is a wrapper around the Cap'n'Proto reader classes that does some extra security
 * checks, e.g. checking if the Message we are reading has the correct payload type
 */
template <class T>
class MessageReader
{
public:
    /**
     * Reads in the SeanerBUS message, returning an Expected which either contains
     * a MessageReader for the given type, or an Error (if decoding failed)
     */
    static Expected<MessageReader<T>, Error> from_msg(msg::Message msg)
    {
        if (msg.payload_type() != T::TYPE)
        {
            return Unexpected(
                Error(fmt::format("Expected payload of type {}, got {} instead", typeid(T).name(),

                                  msg.payload_type_to_str())));
        }

        return { msg };
    }

    MessageReader(const MessageReader<T>&) = delete;
    MessageReader(MessageReader<T>&&) = default;

    MessageReader& operator=(const MessageReader<T>&) = delete;
    MessageReader& operator=(MessageReader&&) = default;

    ~MessageReader() noexcept = default;

    /**
     * Returns the underlying Cap'n'Proto reader. This can be used to
     * query the fields of the message.
     */
    typename T::Reader reader()
    {
        return bld_->getRoot<T>();
    }

private:
    MessageReader(const Message& msg)
    {
        bld_ = std::make_unique<capnp::MallocMessageBuilder>();
        capnp::initMessageBuilderFromFlatArrayCopy(
            kj::ArrayPtr<const capnp::word>(
                reinterpret_cast<const capnp::word*>(msg.payload().data()),
                msg.payload().size() / sizeof(capnp::word)),
            *bld_);
    }

    std::unique_ptr<capnp::MallocMessageBuilder> bld_;
};
} // namespace seanerbus::msg
