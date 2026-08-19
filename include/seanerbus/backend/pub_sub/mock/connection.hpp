// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/backend/pub_sub/connection.hpp>
#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <functional>
#include <map>

namespace seanerbus::client::pub_sub
{
class Connection;
}

/**
 * pub/sub Backend Mock Implementation
 *
 * Useful for testing purposes
 */
namespace seanerbus::backend::pub_sub::mock
{

class Connection : public seanerbus::backend::pub_sub::Connection
{
public:
    Connection(client::pub_sub::Connection& conn);

    void add_events(seanerbus::msg::Address addr, std::vector<Expected<msg::Message, Error>>&& msgs)
    {
        msgs_.emplace(std::piecewise_construct, std::forward_as_tuple(addr),
                      std::forward_as_tuple(std::move(msgs)));
    }

    void handle() override;

    void publish(const msg::Message& message,
                 const std::function<void(client::pub_sub::Connection&, Expected<void, Error>)>&
                     on_publish) override;
    void subscribe(const msg::Address& address,
                   const std::function<void(client::pub_sub::Connection&,
                                            Expected<msg::Message, Error>)>& on_publish) override;

    void shutdown(Expected<void, Error> err) override;

    int get_fd() const override;

    void register_pub_verifier(
        const std::function<void(
            client::pub_sub::Connection&, const msg::Message&,
            std::function<void(client::pub_sub::Connection&, Expected<void, Error>)>)>& verifier)
    {

        verifier_ = verifier;
    }

private:
    int fd_;
    client::pub_sub::Connection& conn_;
    std::map<msg::Address, std::vector<Expected<msg::Message, Error>>> msgs_;
    std::optional<Expected<void, Error>> publish_error_;
    std::function<void(client::pub_sub::Connection&, const msg::Message&,
                       std::function<void(client::pub_sub::Connection&, Expected<void, Error>)>)>
        verifier_;
};
}; // namespace seanerbus::backend::pub_sub::mock
