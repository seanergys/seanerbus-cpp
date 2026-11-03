// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/backend/pub_sub/connection.hpp>
#include <seanerbus/backend/seanerbroker/buffered_stream.hpp>
#include <seanerbus/backend/seanerbroker/message.hpp>
#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <atomic>
#include <functional>
#include <map>
#include <string>

#include "seanerbus/helpers/epoll.hpp"

namespace seanerbus::client
{
class Connection;
}

namespace seanerbus::backend::pub_sub::seanerbroker
{

/**
 * pub/sub backend using the SeanerBroker implementation
 *
 * This will expect an endpoint "seanerbroker://[ip]:[port]
 */
class Connection : public seanerbus::backend::pub_sub::Connection
{
public:
    Connection(const std::string& endpoint, client::Connection& conn);

    void handle() override;

    void shutdown(Expected<void, Error> err) override;

    int get_fd() const override;

    void publish(
        const msg::Message& message,
        const std::function<void(client::Connection&, Expected<void, Error>)>& on_publish) override;

    void subscribe(const msg::Entity& entity,
                   const std::function<void(client::Connection&, Expected<msg::Message, Error>)>&
                       on_publish) override;

private:
    void handle(const seanerbus::backend::seanerbroker::Message& msg);

    backend::seanerbroker::BufferedStream str_;
    helpers::Epoll epoll_;
    client::Connection& conn_;

    std::mutex m_;
    std::atomic_bool in_shutdown_ = false;
    std::map<msg::Entity, std::function<void(client::Connection&, Expected<msg::Message, Error>)>>
        sub_cbs_;
};
}; // namespace seanerbus::backend::pub_sub::seanerbroker
