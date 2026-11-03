// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/backend/req_res/connection.hpp>
#include <seanerbus/backend/seanerbroker/buffered_stream.hpp>
#include <seanerbus/backend/seanerbroker/message.hpp>
#include <seanerbus/helpers/epoll.hpp>
#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <atomic>
#include <functional>
#include <map>
#include <string>

#include <capnp/serialize.h>

namespace seanerbus::client
{
class Connection;
}

namespace seanerbus::backend::req_res::seanerbroker
{

/**
 * pub/sub implementation using the SeanerBroker backend.
 *
 * This expectes endpoints of the form "seanerbroker://[ip]:[port]
 */
class Connection : public seanerbus::backend::req_res::Connection
{
public:
    Connection(const std::string& endpoint, client::Connection& conn);

    void handle() override;

    int get_fd() const override;

    void shutdown(Expected<void, Error> err) override;

    void request(const msg::Message& message,
                 const std::function<void(client::Connection&, Expected<msg::Message, Error>)>&
                     on_finish) override;

    void respond_to(
        const msg::Message& responding_to, const msg::Message& message,
        const std::function<void(client::Connection&, Expected<void, Error>)>& on_respond) override;

    void register_endpoint(
        const msg::Entity& entity,
        const std::function<void(seanerbus::client::Connection&,
                                 Expected<msg::Message, Error> msg)>& on_request) override;

private:
    backend::seanerbroker::BufferedStream str_;
    client::Connection& conn_;
    helpers::Epoll epoll_;

    std::map<uint64_t, backend::seanerbroker::ConnectionId> open_requests_;

    std::map<msg::Entity, std::function<void(client::Connection&, Expected<msg::Message, Error>)>>
        req_cbs_;

    std::map<uint64_t, std::function<void(client::Connection&, Expected<msg::Message, Error>)>>
        res_cbs_;
    std::mutex m_;
    std::atomic_bool in_shutdown_ = false;
};
}; // namespace seanerbus::backend::req_res::seanerbroker
