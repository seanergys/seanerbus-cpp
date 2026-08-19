// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <optional>
#include <utility>

#include <capnp/serialize.h>
#include <kj/exception.h>
#include <seanerbus/msg/msg.capnp.h>
#include <sys/eventfd.h>

#include "seanerbus/helpers/epoll.hpp"

extern "C"
{
#include <fcntl.h>
#include <netdb.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
}

namespace seanerbus::client
{

class Connection;
/**
 * A single connection to the data-plane.
 *
 * One program can hold multiple independent connections to the same data-plane.
 */
class Connection
{
public:
    /**
     * Creates a new connection to the data-plane.
     *
     * @param endpoint The pub/sub endpoint to connect to (e.g. "demobus://localhost:5398")
     */
    Connection() : eventfd_(eventfd(0, 0)), epoll_(helpers::Epoll::create_instance().unwrap_ok())
    {
        epoll_.add_fd(eventfd_, EPOLLIN).unwrap_ok();
    }

    virtual ~Connection() = default;

    Connection(Connection&) = delete;
    Connection(Connection&&) = delete;

    Connection& operator=(Connection&) = delete;
    Connection& operator=(Connection&&) = delete;

    /**
     * Returns a file descriptor with which the connection can be integrated into
     * an event loop (like SimpleEventLoop)
     *
     * Watchers shall only watch this file descriptor for readability.
     *
     * And if it becomes readable, calling handle().
     */
    int get_fd() const
    {
        return epoll_.epoll_fd();
    }

    /**
     * When the file descriptor returned by get_fd() becomes readable, the Connection has pending
     * messages and the event-loop should call handle
     */
    virtual void handle() = 0;

    /**
     * Shuts down the connection, signalling to the event-loop that it should not longer watch this
     * connection.
     * If there are unanswered requests, they are canceled by the Connection by calling the
     * request-response callback with an Error("Canceled because of shutdown").
     *
     * @param res Used to indicate wether the Connection was shutdown normally or abnormally.
     */
    virtual void shutdown(Expected<void, Error> res = Expected<void, Error>()) = 0;

    /**
     * Checks if the connection has been shutdown, e.g. if shutdown() has been called.
     */
    bool is_shutdown() const
    {
        return res_.has_value();
    }

    /**
     * If the connection has been shutdown, then with this call it can be retrieved
     * whether the connection was shutdown normally or abnormally.
     */
    const Expected<void, Error>& result() const
    {
        if (!res_.has_value())
        {
            throw std::runtime_error("Connection is not shutdown yet!");
        }
        return std::move(res_.value());
    }

protected:
    /**
     * When no callback is given, default_completion_action will be called instead.
     *
     * default_completion_action checks the result of the operation, and if it
     * is an error, shutsdown the connection.
     */
    static void default_completion_action(Connection& connection, Expected<void, Error> res)
    {
        if (!res.ok())
        {
            connection.shutdown(Unexpected(res.unwrap_error()));
        }
    }

    int eventfd_;
    helpers::Epoll epoll_;
    std::optional<Expected<void, Error>> res_ = std::nullopt;

    bool in_shutdown_ = false;
};
} // namespace seanerbus::client
