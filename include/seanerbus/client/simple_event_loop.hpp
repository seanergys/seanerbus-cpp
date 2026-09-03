// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/epoll.hpp>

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
    SimpleEventLoop(Connection& conn);

    SimpleEventLoop(SimpleEventLoop&) = delete;
    SimpleEventLoop(SimpleEventLoop&&) = delete;

    SimpleEventLoop& operator=(SimpleEventLoop&) = delete;
    SimpleEventLoop& operator=(SimpleEventLoop&&) = delete;
    virtual ~SimpleEventLoop() = default;

    /**
     * Runs the event-loop, effectively poll()-ing on the underlying fd and notifying try_read() and
     * try_write() when it is appropriate.
     */
    void run();

protected:
    virtual void sigint_handler()
    {
        conn_.shutdown(Expected<void, Error>());
    }

    static void timeout_handler()
    {
    }

    Connection& conn_;
    int signal_fd_ = -1;

    helpers::Epoll epoll_;
};
} // namespace seanerbus
