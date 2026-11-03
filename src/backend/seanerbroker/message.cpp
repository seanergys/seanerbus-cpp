// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <capnp/message.h>

#include <seanerbus/backend/seanerbroker/message.hpp>
#include <seanerbus/msg/message.hpp>

#include <capnp/blob.h>
#include <capnp/serialize.h>
#include <seanerbus/seanerbroker/seanerbroker.capnp.h>

extern "C"
{
#include <sys/socket.h>
}

namespace seanerbus::backend::seanerbroker
{
Message Message::from_msg(::Message::Reader& rd)
{
    Message res;

    res.type = rd.getType();

    auto entity_rd = rd.getAddress();
    res.matching_id = rd.getMatchingId();
    res.entity = msg::Entity(entity_rd.getUpper(), entity_rd.getLower());

    if (rd.hasFrom())
    {
        auto from_rd = rd.getFrom();
        res.from = ConnectionId({ from_rd.getUpper(), from_rd.getLower() });
    }
    if (rd.hasTo())
    {
        auto to_rd = rd.getFrom();
        res.to = ConnectionId({ to_rd.getUpper(), to_rd.getLower() });
    }

    res.payload.resize(rd.getPayload().size());
    memcpy(res.payload.data(), rd.getPayload().begin(), rd.getPayload().size());

    res.payload_type = rd.getPayloadType();

    return res;
}

std::vector<std::byte> Message::to_capnp_buf()
{
    capnp::MallocMessageBuilder message;
    ::Message::Builder sub_msg = message.initRoot<::Message>();

    sub_msg.setType(type);
    auto msg_uuid = sub_msg.initAddress();
    msg_uuid.setUpper(this->entity.u_.upper);
    msg_uuid.setLower(entity.u_.lower);

    auto msg_to = sub_msg.initTo();
    msg_to.setUpper(to.u_.upper);
    msg_to.setLower(to.u_.lower);

    auto msg_from = sub_msg.initFrom();
    msg_from.setUpper(from.u_.upper);
    msg_from.setLower(from.u_.lower);

    sub_msg.setMatchingId(this->matching_id);

    sub_msg.setPayload(
        capnp::Data::Reader(reinterpret_cast<const kj::byte*>(payload.data()), payload.size()));
    sub_msg.setPayloadType(payload_type);

    auto enc = capnp::messageToFlatArray(message);

    std::vector<std::byte> vec;

    vec.resize(enc.asBytes().size());

    memcpy(vec.data(), enc.asBytes().begin(), enc.asBytes().size());
    return vec;
}

Message Message::subscribe(const msg::Entity& entity)
{
    Message res;

    res.type = ::Message::MessageType::SUBSCRIBE;
    res.entity = entity;
    return res;
}

Message Message::publish(const msg::Entity& entity, uint64_t payload_type,
                         const std::vector<std::byte>& payload)
{
    Message res;

    res.type = ::Message::MessageType::PUBLISH;
    res.entity = entity;
    res.payload = payload;
    res.payload_type = payload_type;
    return res;
}

Message Message::request(const msg::Entity& entity, uint64_t payload_type,
                         const std::vector<std::byte>& payload, uint64_t matching_id)
{
    Message res;

    res.type = ::Message::MessageType::REQUEST;
    res.matching_id = matching_id;
    res.entity = entity;
    res.payload = payload;
    res.payload_type = payload_type;
    return res;
}

Message Message::response(const msg::Entity& entity, uint64_t payload_type,
                          const std::vector<std::byte>& payload, uint64_t matching_id,
                          ConnectionId to)
{
    Message res;

    res.type = ::Message::MessageType::RESPONSE;
    res.to = to;
    res.matching_id = matching_id;
    res.entity = entity;
    res.payload = payload;
    res.payload_type = payload_type;

    return res;
}

Message Message::register_endpoint(const msg::Entity& entity)
{
    Message res;

    res.type = ::Message::MessageType::REGISTER;
    res.entity = entity;
    res.payload_type = 0;
    res.payload = std::vector<std::byte>();

    return res;
}
} // namespace seanerbus::backend::seanerbroker
