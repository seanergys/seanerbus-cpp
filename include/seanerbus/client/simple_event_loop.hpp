// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/client/connection.hpp>

#include "seanerbus/helpers/epoll.hpp"

extern "C"
{
#include <poll.h>
#include <sys/signalfd.h>
}

/**
 * A very simple poll() based event-loop, holding one Connection.
 *
 */
namespace seanerbus::client
{
class SimpleEventLoop
{
public:
    /**
     * Creates a new SimpleEventLoop that handles the given connection
     */
    SimpleEventLoop(Connection& connection);

    SimpleEventLoop(SimpleEventLoop&) = delete;
    SimpleEventLoop(SimpleEventLoop&&) = delete;

    SimpleEventLoop& operator=(SimpleEventLoop&) = delete;
    SimpleEventLoop& operator=(SimpleEventLoop&&) = delete;
    virtual ~SimpleEventLoop() = default;

    /**
     * Register a handler for SIGINT (Ctrl-C)
     *
     * The default shutsdown the event loop.
     *
     * @param on_sigint a void func(Connection&) function which is called on SIGINT
     */
    void register_on_sigint(std::function<void(Connection&)>& on_sigint);

    /**
     * Register a handler for poll timeouts.
     *
     * The default handler does nothing.
     *
     * @param on_timeout a void func(Connection&) function which is called on poll() timeout
     */
    void register_on_timeout(std::function<void(Connection&)>& on_timeout);

    /**
     * Runs the event-loop, effectively poll()-ing on the underlying fd and notifying try_read() and
     * try_write() when it is appropriate.
     */
    [[nodiscard]] Expected<void, Error> run();

private:
    static void default_sigint_handler(Connection& conn)
    {
        conn.shutdown(Expected<void, Error>());
    }

    static void default_timeout_handler(Connection& conn [[maybe_unused]])
    {
    }

    int signal_fd_ = -1;
    Connection& connection_;

    helpers::Epoll epoll_;

    std::function<void(Connection&)> on_sigint_;
    std::function<void(Connection&)> on_timeout_;
};
} // namespace seanerbus
