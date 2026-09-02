// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT
#pragma once

#include <seanerbus/msg/message.hpp>

#include <vector>

#include <cstdint>

#include <fmt/format.h>
#include <seanerbus/demobus/demobus.capnp.h>

namespace seanerbus::backend::demobus
{

struct ConnectionId
{
    ConnectionId() = default;

    ConnectionId(msg::Uuid u) : u_(u)
    {
    }

    msg::Uuid u_;
};

class Message
{
public:
    /**
     * Different constructors for different message types
     */
    static Message subscribe(const msg::Address& addr);
    static Message publish(const msg::Address& addr, uint64_t payload_type,
                           const std::vector<std::byte>& payload);
    static Message request(const msg::Address& addr, uint64_t payload_type,
                           const std::vector<std::byte>& payload, uint64_t matching_id);
    static Message response(const msg::Address& address, uint64_t payload_type,
                            const std::vector<std::byte>& payload, uint64_t matching_id,
                            ConnectionId to);
    static Message register_endpoint(const msg::Address& addr);

    static Message from_msg(::Message::Reader& rd);

    msg::Message to_msg() const
    {
        return msg::Message{ address, payload_type, payload, matching_id };
    }

    std::vector<std::byte> to_capnp_buf();

private:

public:
    ::Message::MessageType type;
    uint64_t matching_id = 0;
    ConnectionId to;
    ConnectionId from;
    msg::Address address = msg::Address(msg::Uuid{ 0, 0 });
    uint64_t payload_type = 0;
    std::vector<std::byte> payload;
};
} // namespace seanerbus::backend::demobus
