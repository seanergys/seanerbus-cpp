// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/client/connection.hpp>

#include <system_error>

#include <csignal>
#include <cstring>

#include <bits/types/sigset_t.h>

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
    SimpleEventLoop(Connection& connection)
    : connection_(connection), on_sigint_(default_sigint_handler),
      on_timeout_(default_timeout_handler)
    {
        pfds[0].fd = connection_.get_fd();
        pfds[0].events = POLLIN;
        pfds[0].revents = 0;

        sigset_t mask;
        sigemptyset(&mask);
        sigaddset(&mask, SIGINT);

        if (sigprocmask(SIG_BLOCK, &mask, nullptr) == -1)
        {
            throw std::system_error(errno, std::system_category());
        }
        pfds[1].fd = signalfd(-1, &mask, 0);
        pfds[1].events = POLLIN;
        pfds[1].revents = 0;
    }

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
    void register_on_sigint(std::function<void(Connection&)>& on_sigint)
    {
        on_sigint_ = on_sigint;
    }

    /**
     * Register a handler for poll timeouts.
     *
     * The default handler does nothing.
     *
     * @param on_timeout a void func(Connection&) function which is called on poll() timeout
     */
    void register_on_timeout(std::function<void(Connection&)>& on_timeout)
    {
        on_timeout_ = on_timeout;
    }

    virtual void timeout_handler()
    {
    }

    /**
     * Runs the event-loop, effectively poll()-ing on the underlying fd and notifying try_read() and
     * try_write() when it is appropriate.
     */
    void run()
    {
        while (true)
        {

            if (connection_.needs_to_write())
            {
                pfds[0].events = POLLIN | POLLOUT;
            }
            else
            {
                pfds[0].events = POLLIN;
            }
            if (connection_.is_shutdown())
            {
                return;
            }
            const int ret = poll(pfds, 2, 2000);

            if (ret == 0)
            {
                on_timeout_(connection_);
                continue;
            }

            if (ret == -1)
            {
                connection_.poll_error(strerror(errno));
            }

            if (pfds[0].revents & POLLIN)
            {
                connection_.try_read();
            }
            if (pfds[0].revents & POLLOUT)
            {
                connection_.try_write();
            }

            if (pfds[1].revents & POLLIN)
            {
                on_sigint_(connection_);
            }
        }
    }

private:
    static void default_sigint_handler(Connection& conn)
    {
        conn.shutdown();
    }

    static void default_timeout_handler(Connection& conn [[maybe_unused]])
    {
    }

    struct pollfd pfds[3];

    Connection& connection_;

    std::function<void(Connection&)> on_sigint_;
    std::function<void(Connection&)> on_timeout_;
};
} // namespace seanerbus
