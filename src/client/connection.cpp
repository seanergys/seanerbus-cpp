// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/connection.hpp>

namespace seanerbus::client
{
Connection::Connection(const std::string& pub_sub_endpoint, const std::string& req_res_endpoint)
: epoll_(helpers::Epoll::create_instance().unwrap_ok()), eventfd_(eventfd(0, 0)),
  pub_sub_conn_(backend::get_pub_sub_backend_for_url(*this, pub_sub_endpoint)),
  req_res_conn_(backend::get_req_res_backend_for_url(*this, req_res_endpoint))
{
    epoll_.add_fd(eventfd_, EPOLLIN).unwrap_ok();
    epoll_.add_fd(pub_sub_conn_->get_fd(), EPOLLIN).unwrap_ok();
    epoll_.add_fd(req_res_conn_->get_fd(), EPOLLIN).unwrap_ok();
}

void Connection::publish(const msg::Message& msg,
                         const std::function<void(Connection&, Expected<void, Error>)>& on_publish)
{
    pub_sub_conn_->publish(msg, on_publish);
}

void Connection::subscribe(
    const msg::Entity& entity,
    const std::function<void(Connection&, Expected<msg::Message, Error>)>& on_publish)
{
    pub_sub_conn_->subscribe(entity, on_publish);
}

void Connection::handle()
{
    auto res = epoll_.wait().unwrap_ok();

    if (!res.has_value())
    {
        return;
    }

    const int fd = res.value().data.fd;

    if (fd == eventfd_)
    {
        return;
    }

    if (fd == pub_sub_conn_->get_fd())
    {
        pub_sub_conn_->handle();
        return;
    }

    if (fd == req_res_conn_->get_fd())
    {
        req_res_conn_->handle();
        return;
    }
}

backend::pub_sub::Connection& Connection::get_pub_sub_backend()
{
    return *pub_sub_conn_;
}

backend::req_res::Connection& Connection::get_req_res_backend()
{
    return *req_res_conn_;
}

void Connection::shutdown(Expected<void, Error> res)
{
    if (!in_shutdown_)
    {
        in_shutdown_ = true;
        if (!res.ok())
        {
            auto err = res.unwrap_error();
            pub_sub_conn_->shutdown(Unexpected(Error(err)));
            req_res_conn_->shutdown(Unexpected(Error(err)));
            res_ = std::make_optional(Expected<void, Error>(Error(err)));
        }
        else
        {
            pub_sub_conn_->shutdown(Expected<void, Error>());
            req_res_conn_->shutdown(Expected<void, Error>());
            res_ = std::make_optional(Expected<void, Error>());
        }
        // Signal a wake-up so that the event loop can notice the shutdown;
        uint64_t sentinel = 1;
        write(eventfd_, &sentinel, sizeof(sentinel));
    }
}

void Connection::register_endpoint(
    const msg::Entity& entity,
    const std::function<void(Connection&, Expected<msg::Message, Error> msg)>& on_request)
{
    req_res_conn_->register_endpoint(entity, on_request);
}

void Connection::respond_to(
    const msg::Message& responding_to, const msg::Message& msg,
    const std::function<void(Connection&, Expected<void, Error>)>& on_respond)
{
    req_res_conn_->respond_to(responding_to, msg, on_respond);
}

void Connection::request(
    const msg::Message& message,
    const std::function<void(Connection&, Expected<msg::Message, Error>)>& on_finish)
{
    req_res_conn_->request(message, on_finish);
}

} // namespace seanerbus::client
