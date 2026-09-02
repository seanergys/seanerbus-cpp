// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/backend/pub_sub/mock/connection.hpp>

#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/noexcept.hpp>

extern "C"
{
#include <poll.h>
#include <sys/eventfd.h>
}

namespace seanerbus::backend::pub_sub::mock
{

Connection::Connection(client::pub_sub::Connection& conn) : fd_(eventfd(0, 0)), conn_(conn)
{
}

void Connection::handle()
{
}

int Connection::get_fd() const
{
    return fd_;
}

void Connection::publish(
    const msg::Message& message,
    const std::function<void(client::pub_sub::Connection&, Expected<void, Error>)>& on_publish)
{
    verifier_(conn_, message, on_publish);
}

void Connection::subscribe(const msg::Address& address,
                           const std::function<void(client::pub_sub::Connection&,
                                                    Expected<msg::Message, Error>)>& on_publish)
{
    if (!msgs_.count(address))
    {
        on_publish(conn_, Unexpected(Error("No such addresses!")));
    }
}

void Connection::shutdown(Expected<void, Error> err)
{
    err.unwrap_ok();
}
}; // namespace seanerbus::backend::pub_sub::mock
