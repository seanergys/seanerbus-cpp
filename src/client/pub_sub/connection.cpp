// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/pub_sub/connection.hpp>

#include <seanerbus/backend/helper.hpp>

namespace seanerbus::client::pub_sub
{
Connection::Connection(const std::string& endpoint)
: conn_(backend::get_pub_sub_backend_for_url(*this, endpoint))

{
    epoll_.add_fd(conn_->get_fd(), EPOLLIN).unwrap_ok();
}

Connection::~Connection() = default;

void Connection::publish(const msg::Message& msg,
                         const std::function<void(Connection&, Expected<void, Error>)>& on_publish)
{
    conn_->publish(msg, on_publish);
}

void Connection::subscribe(
    const msg::Address& address,
    const std::function<void(Connection&, Expected<msg::Message, Error>)>& on_publish)
{
    conn_->subscribe(address, on_publish);
}

void Connection::handle()
{
    auto res = epoll_.wait().unwrap_ok();

    if (!res.has_value())
    {
        return;
    }

    if (res->data.fd == eventfd_)
    {
        return;
    }
    conn_->handle();
}

backend::pub_sub::Connection& Connection::get_backend()
{
    return *conn_;
}

void Connection::shutdown(Expected<void, Error> res)
{
    if (!in_shutdown_)
    {
        uint64_t sentinel = 1;
        write(eventfd_, &sentinel, sizeof(sentinel));
        in_shutdown_ = true;
        if (!res.ok())
        {
            auto err = res.unwrap_error();
            conn_->shutdown(Unexpected(Error(err)));
            res_ = std::make_optional(Expected<void, Error>(Error(err)));
        }
        else
        {
            conn_->shutdown(Expected<void, Error>());
            res_ = std::make_optional(Expected<void, Error>());
        }
    }
}

} // namespace seanerbus::client::pub_sub
