// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/backend/req_res/demobus/connection.hpp>

#include <seanerbus/backend/demobus/error_payload.hpp>
#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/epoll.hpp>
#include <seanerbus/helpers/noexcept.hpp>

#include <mutex>

extern "C"
{
#include <poll.h>
}

namespace seanerbus::backend::req_res::demobus
{
Connection::Connection(const std::string& endpoint, client::Connection& conn)
: str_(endpoint, conn), epoll_(helpers::Epoll::create_instance().unwrap_ok()), conn_(conn)
{
    epoll_.add_fd(str_.get_fd(), EPOLLIN).unwrap_ok();
}

int Connection::get_fd() const
{
    return epoll_.epoll_fd();
}

void Connection::handle()
{
    auto res = epoll_.wait();

    if (!res.ok())
    {
        conn_.shutdown(Unexpected(res.unwrap_error()));
        return;
    }

    auto ev = res.unwrap_ok();

    if (!ev.has_value())
    {
        return;
    }

    str_.handle();

    while (true)
    {
        auto res = str_.dequeue();

        if (!res.has_value())
        {
            break;
        }

        try
        {
            auto msg = std::move(res.value());
            switch (msg.type)
            {
            case ::Message::MessageType::REQUEST:
            {
                m_.lock();
                open_requests_[msg.matching_id] = msg.from;
                auto cb = req_cbs_.at(msg.entity);
                m_.unlock();
                cb(conn_, msg.to_msg());
            }
                break;

            case ::Message::MessageType::RESPONSE:
            {
                m_.lock();
                auto cb = res_cbs_.at(msg.matching_id);
                m_.unlock();
                cb(conn_, msg.to_msg());
            }
                break;
            case ::Message::MessageType::ERROR:
            {
                auto err = backend::demobus::ErrorPayload::from_payload(msg.payload);
                m_.lock();
                if (res_cbs_.count(msg.matching_id) != 0)
                {
                    auto cb = res_cbs_.at(msg.matching_id);
                    m_.unlock();
                    cb(conn_, Unexpected(Error(err.str)));
                }
                else
                {
                    m_.unlock();
                    conn_.shutdown(Unexpected(Error(err.str)));
                }
            }
            default:
                conn_.shutdown(Unexpected(Error("Unknown msg type!")));
            }
        }
        catch (std::exception& e)
        {
            conn_.shutdown(
                Unexpected(Error(fmt::format("Unhandled exception in callback: {}", e.what()))));
        }
    }
}

void Connection::request(
    const msg::Message& message,
    const std::function<void(client::Connection&, Expected<msg::Message, Error>)>& on_finish)
{
    auto msg = backend::demobus::Message::request(message.entity(), message.payload_type_as_int(),
                                                  message.payload(), message.matching_id());

    str_.enqueue(std::move(msg), [on_finish](auto& conn, Expected<msg::Message, Error> msg) {
        on_finish(reinterpret_cast<client::Connection&>(conn), std::move(msg));
    });

    m_.lock();
    res_cbs_.emplace(std::piecewise_construct, std::forward_as_tuple(message.matching_id()),
                     std::forward_as_tuple(on_finish));
    m_.unlock();
}

void Connection::respond_to(
    const msg::Message& responding_to, const msg::Message& message,
    const std::function<void(client::Connection&, Expected<void, Error>)>& on_respond)
{
    str_.enqueue(backend::demobus::Message::response(
                     responding_to.entity(), message.payload_type_as_int(), message.payload(),
                     responding_to.matching_id(), open_requests_.at(responding_to.matching_id())),
                 [on_respond](auto& conn, Expected<void, Error> msg) {
                     on_respond(reinterpret_cast<client::Connection&>(conn), std::move(msg));
                 });

    m_.lock();
    open_requests_.erase(responding_to.matching_id());
    m_.unlock();
}

void Connection::register_endpoint(
    const msg::Entity& entity,
    const std::function<void(seanerbus::client::Connection&, Expected<msg::Message, Error> msg)>&
        on_request)
{
    str_.enqueue(backend::demobus::Message::register_endpoint(entity),
                 [on_request](auto& conn, Expected<msg::Message, Error> msg) {
                     on_request(reinterpret_cast<client::Connection&>(conn), std::move(msg));
                 });

    m_.lock();
    req_cbs_.emplace(std::piecewise_construct, std::forward_as_tuple(entity),
                     std::forward_as_tuple(on_request));
    m_.unlock();
}

void Connection::shutdown(Expected<void, Error> err)
{
    // The CBs might call shutdown some more with further errors, but dont mind them
    if (!in_shutdown_.exchange(true))
    {
        if (err.ok())
        {
            str_.flush_stream(Unexpected(Error("Connection shutdown, canceling callbacks!")));
        }
        else
        {
            str_.flush_stream(Unexpected(err.unwrap_error()));
        }
    }
}
}; // namespace seanerbus::backend::req_res::demobus
