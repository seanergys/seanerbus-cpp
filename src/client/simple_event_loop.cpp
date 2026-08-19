// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/simple_event_loop.hpp>

#include <sys/epoll.h>

#include "seanerbus/client/pub_sub/connection.hpp"
#include "seanerbus/client/req_res/connection.hpp"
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
SimpleEventLoop::SimpleEventLoop() : epoll_(helpers::Epoll::create_instance().unwrap_ok())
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
}

void SimpleEventLoop::register_pub_sub_connection(pub_sub::Connection& conn)
{
    pub_sub_conn_ = conn;

    epoll_.add_fd(pub_sub_conn_.value().get().get_fd(), EPOLLIN).unwrap_ok();
}

void SimpleEventLoop::register_req_res_connection(req_res::Connection& conn)
{
    req_res_conn_ = conn;
    epoll_.add_fd(req_res_conn_.value().get().get_fd(), EPOLLIN).unwrap_ok();
}

void SimpleEventLoop::run()
{
    while (true)
    {
        auto res = epoll_.wait_blocking();

        if (!res.unwrap_ok())
        {
            if (pub_sub_conn_.has_value())
            {
                pub_sub_conn_->get().shutdown(Unexpected(res.unwrap_error()));
            }
            if (req_res_conn_.has_value())
            {
                pub_sub_conn_->get().shutdown(Unexpected(res.unwrap_error()));
            }
        }
        if (pub_sub_conn_.has_value() && pub_sub_conn_->get().is_shutdown())
        {
            epoll_.delete_fd(pub_sub_conn_->get().get_fd()).unwrap_ok();
        }
        if (req_res_conn_.has_value() && req_res_conn_->get().is_shutdown())
        {
            epoll_.delete_fd(req_res_conn_->get().get_fd()).unwrap_ok();
        }

        if ((!pub_sub_conn_.has_value() || pub_sub_conn_->get().is_shutdown()) &&
            (!req_res_conn_.has_value() || req_res_conn_->get().is_shutdown()))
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
            if (pub_sub_conn_.has_value() && pub_sub_conn_->get().get_fd() == fd.value().data.fd)
            {
                pub_sub_conn_->get().handle();
            }
            if (req_res_conn_.has_value() && req_res_conn_->get().get_fd() == fd.value().data.fd)
            {
                req_res_conn_->get().handle();
            }
        }
    }
}

}; // namespace seanerbus::client
