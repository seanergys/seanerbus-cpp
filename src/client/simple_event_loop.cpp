// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/simple_event_loop.hpp>

#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/epoll.hpp>

#include <sys/epoll.h>

extern "C"
{
#include <signal.h>
}

namespace seanerbus::client
{
/**
 * Creates a new SimpleEventLoop that handles the given connection
 */
SimpleEventLoop::SimpleEventLoop(client::Connection& conn)
: conn_(conn), epoll_(helpers::Epoll::create_instance().unwrap_ok())
{
    sigset_t mask;
    sigemptyset(&mask);
    // sigaddset(&mask, SIGINT);

    // if (sigprocmask(SIG_BLOCK, &mask, nullptr) == -1)
    //{
    //     throw std::system_error(errno, std::system_category());
    // }
    signal_fd_ = signalfd(-1, &mask, 0);

    epoll_.add_fd(signal_fd_, EPOLLIN).unwrap_ok();
    epoll_.add_fd(conn_.get_fd(), EPOLLIN).unwrap_ok();
}

void SimpleEventLoop::run()
{
    while (true)
    {
        auto res = epoll_.wait_blocking();

        if (!res.unwrap_ok())
        {
            conn_.shutdown(Unexpected(res.unwrap_error()));
        }

        if (conn_.is_shutdown())
        {
            return;
        }

        auto fd = res.unwrap_ok();

        if (!fd.has_value())
        {
            continue;
        }

        if (fd.value().data.fd == signal_fd_)
        {
            sigint_handler();
        }
        else
        {
            conn_.handle();
        }
    }
}

}; // namespace seanerbus::client
