// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/backend/req_res/connection.hpp>
#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <functional>

namespace seanerbus::client::req_res
{
class Connection;
}

namespace seanerbus::backend::req_res::mock
{

class Connection : public seanerbus::backend::req_res::Connection
{
public:
    Connection(client::req_res::Connection& conn);

    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

    Connection(Connection&& other) noexcept : fd_(other.fd_), conn_(other.conn_)
    {
        other.fd_ = -1;
    }

    Connection& operator=(Connection&& other) noexcept;
    ~Connection() override;

    void request(const msg::Message& message,
                 const std::function<void(client::req_res::Connection&,
                                          Expected<msg::Message, Error>)>& on_finish) override;

    void respond_to(const msg::Message& responding_to, const msg::Message& message,
                    const std::function<void(client::req_res::Connection&, Expected<void, Error>)>&
                        on_respond) override;

    void register_endpoint(
        const msg::Address& addr,
        const std::function<void(seanerbus::client::req_res::Connection&,
                                 Expected<msg::Message, Error> msg)>& on_request) override;

    void shutdown(Expected<void, Error> err) override;

    int get_fd() const override;
    void handle() override;

private:
    int fd_;
    client::req_res::Connection& conn_;
};
}; // namespace seanerbus::backend::req_res::mock
