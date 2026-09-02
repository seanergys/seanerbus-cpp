// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/backend/demobus/buffered_stream.hpp>
#include <seanerbus/backend/demobus/message.hpp>
#include <seanerbus/backend/pub_sub/connection.hpp>
#include <seanerbus/client/pub_sub/connection.hpp>
#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <functional>
#include <map>
#include <string>

#include "seanerbus/helpers/epoll.hpp"

namespace seanerbus::client::pub_sub
{
class Connection;
}

namespace seanerbus::backend::pub_sub::demobus
{

/**
 * pub/sub backend using the DemoBUS implementation
 *
 * This will expect an endpoint "demobus://[ip]:[port]
 */
class Connection : public seanerbus::backend::pub_sub::Connection
{
public:
    Connection(const std::string& endpoint, client::pub_sub::Connection& conn);

    void handle() override;

    void shutdown(Expected<void, Error> err) override;

    int get_fd() const override;

    void publish(const msg::Message& message,
                 const std::function<void(client::pub_sub::Connection&, Expected<void, Error>)>&
                     on_publish) override;

    void subscribe(const msg::Address& address,
                   const std::function<void(client::pub_sub::Connection&,
                                            Expected<msg::Message, Error>)>& on_publish) override;

private:
    void handle(const seanerbus::backend::demobus::Message& msg);

    backend::demobus::BufferedStream str_;
    helpers::Epoll epoll_;
    client::pub_sub::Connection& conn_;

    bool in_shutdown_ = false;
    std::map<msg::Address,
             std::function<void(client::pub_sub::Connection&, Expected<msg::Message, Error>)>>
        sub_cbs_;
};
}; // namespace seanerbus::backend::pub_sub::demobus
