// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/simple_event_loop.hpp>

#include <sys/epoll.h>

#include "seanerbus/helpers/epoll.hpp"

extern "C"
{
#include <signal.h>
}

namespace seanerbus::client
{
/**
 * Creates a new SimpleEventLoop that handles the given connection
 */
SimpleEventLoop::SimpleEventLoop(Connection& connection)
: connection_(connection), on_sigint_(default_sigint_handler), on_timeout_(default_timeout_handler),
  epoll_(helpers::Epoll::create_instance().unwrap_ok())
{
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT);

    if (sigprocmask(SIG_BLOCK, &mask, nullptr) == -1)
    {
        throw std::system_error(errno, std::system_category());
    }
    signal_fd_ = signalfd(-1, &mask, 0);

    epoll_.add_fd(signal_fd_, EPOLLIN).unwrap_ok();
    epoll_.add_fd(connection_.get_fd(), EPOLLIN).unwrap_ok();
}

/**
 * Register a handler for SIGINT (Ctrl-C)
 *
 * The default shutsdown the event loop.
 *
 * @param on_sigint a void func(Connection&) function which is called on SIGINT
 */
void SimpleEventLoop::register_on_sigint(std::function<void(Connection&)>& on_sigint)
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
void SimpleEventLoop::register_on_timeout(std::function<void(Connection&)>& on_timeout)
{
    on_timeout_ = on_timeout;
}

/**
 * Runs the event-loop, effectively poll()-ing on the underlying fd and notifying try_read() and
 * try_write() when it is appropriate.
 */
[[nodiscard]] Expected<void, Error> SimpleEventLoop::run()
{
    while (true)
    {
        if (connection_.is_shutdown())
        {
            return connection_.result();
        }
        auto res = epoll_.wait_blocking();

        if (!res.unwrap_ok())
        {
            connection_.shutdown(Unexpected(res.unwrap_error()));
        }

        auto fd = res.unwrap_ok();

        if (!fd.has_value())
        {
            continue;
        }

        if (fd.value().data.fd == signal_fd_)
        {
            on_sigint_(connection_);
        }
        else
        {
            connection_.handle();
        }
    }
}

}; // namespace seanerbus::client
