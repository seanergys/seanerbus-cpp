// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/backend/req_res/mock/connection.hpp>

#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/noexcept.hpp>

extern "C"
{
#include <poll.h>
#include <sys/eventfd.h>
}

namespace seanerbus::backend::req_res::mock
{
Connection& Connection::operator=(Connection&& other) noexcept
{
    fd_ = other.fd_;
    other.fd_ = -1;

    return *this;
}

Connection::Connection(client::req_res::Connection& conn) : fd_(eventfd(0, 0)), conn_(conn)
{
}

Connection::~Connection()
{
    if (fd_ != -1)
    {
        close(fd_);
    }
}

void Connection::handle()
{
}

int Connection::get_fd() const
{
    return fd_;
}

void Connection::request(const msg::Message& message,
                         const std::function<void(client::req_res::Connection&,
                                                  Expected<msg::Message, Error>)>& on_finish)
{
}

void Connection::respond_to(
    const msg::Message& responding_to, const msg::Message& message,
    const std::function<void(client::req_res::Connection&, Expected<void, Error>)>& on_respond)
{
}

void Connection::register_endpoint(
    const msg::Address& addr,
    const std::function<void(seanerbus::client::req_res::Connection&,
                             Expected<msg::Message, Error> msg)>& on_request)
{
}

void Connection::shutdown(Expected<void, Error> err)
{
}
}; // namespace seanerbus::backend::req_res::mock
