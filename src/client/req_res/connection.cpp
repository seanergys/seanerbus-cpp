// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/req_res/connection.hpp>

#include <seanerbus/backend/helper.hpp>

namespace seanerbus::client::req_res
{
Connection::Connection(const std::string& endpoint)
: conn_(backend::get_req_res_backend_for_url(*this, endpoint))
{
    epoll_.add_fd(conn_->get_fd(), EPOLLIN).unwrap_ok();
}

Connection::~Connection() = default;

void Connection::register_endpoint(
    const msg::Address& addr,
    const std::function<void(Connection&, Expected<msg::Message, Error> msg)>& on_request)
{
    conn_->register_endpoint(addr, on_request);
}

void Connection::respond_to(
    const msg::Message& responding_to, const msg::Message& msg,
    const std::function<void(Connection&, Expected<void, Error>)>& on_respond)
{
    conn_->respond_to(responding_to, msg, on_respond);
}

void Connection::request(
    const msg::Message& message,
    const std::function<void(Connection&, Expected<msg::Message, Error>)>& on_finish)
{
    conn_->request(message, on_finish);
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

backend::req_res::Connection& Connection::get_backend()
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

} // namespace seanerbus::client::req_res
