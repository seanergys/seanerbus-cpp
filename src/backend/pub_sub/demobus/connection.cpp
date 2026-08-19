// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/backend/pub_sub/demobus/connection.hpp>

#include <seanerbus/backend/demobus/error_payload.hpp>
#include <seanerbus/backend/demobus/message.hpp>
#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/noexcept.hpp>

#include "seanerbus/msg/message.hpp"

extern "C"
{
#include <poll.h>
}

namespace seanerbus::backend::pub_sub::demobus
{

Connection::Connection(const std::string& endpoint, client::pub_sub::Connection& conn)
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
    }

    auto ev = res.unwrap_ok();

    // No event to handle, just return
    if (!ev.has_value())
    {
        return;
    }

    str_.handle();

    // TODO: This is the DemoBUS so performance 404 not found, but
    // I think we maybe want to go back to the event loop after each message read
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
            case ::Message::MessageType::PUBLISH:
            {
                sub_cbs_.at(msg.address)(
                    conn_, std::move(Expected<msg::Message, Error>(std::move(msg.to_msg()))));
                break;
            }
            case ::Message::MessageType::ERROR:
            {
                auto err = backend::demobus::ErrorPayload::from_payload(msg.payload);
                conn_.shutdown(Unexpected(Error(err.str)));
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

void Connection::publish(
    const msg::Message& message,
    const std::function<void(client::pub_sub::Connection&, Expected<void, Error>)>& on_publish)
{
    str_.enqueue(backend::demobus::Message::publish(
                     message.address(), message.payload_type_as_int(), message.payload()),
                 [on_publish](auto& conn, Expected<void, Error> msg) {
                     on_publish(reinterpret_cast<client::pub_sub::Connection&>(conn),
                                std::move(msg));
                 });
}

void Connection::subscribe(const msg::Address& address,
                           const std::function<void(client::pub_sub::Connection&,
                                                    Expected<msg::Message, Error>)>& on_publish)
{
    str_.enqueue(backend::demobus::Message::subscribe(address),
                 [on_publish](auto& conn, Expected<msg::Message, Error> msg) {
                     on_publish(reinterpret_cast<client::pub_sub::Connection&>(conn),
                                std::move(msg));
                 });

    sub_cbs_.emplace(std::piecewise_construct, std::forward_as_tuple(address),
                     std::forward_as_tuple(on_publish));
}

void Connection::shutdown(Expected<void, Error> err)
{
    // We might get cascading errors due to the shutdown canceling all
    // in-flight messages.
    //
    // So ignore every message but the first.
    if (!in_shutdown_)
    {
        in_shutdown_ = true;

        str_.flush_stream(std::move(err));
    }
}
}; // namespace seanerbus::backend::pub_sub::demobus
