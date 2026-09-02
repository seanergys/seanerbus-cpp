// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/client/pub_sub/connection.hpp>
#include <seanerbus/client/req_res/connection.hpp>
#include <seanerbus/helpers/epoll.hpp>

#include <functional>
#include <optional>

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
    SimpleEventLoop();

    SimpleEventLoop(SimpleEventLoop&) = delete;
    SimpleEventLoop(SimpleEventLoop&&) = delete;

    SimpleEventLoop& operator=(SimpleEventLoop&) = delete;
    SimpleEventLoop& operator=(SimpleEventLoop&&) = delete;
    virtual ~SimpleEventLoop() = default;

    void register_pub_sub_connection(pub_sub::Connection& conn);
    void register_req_res_connection(req_res::Connection& conn);
    /**
     * Runs the event-loop, effectively poll()-ing on the underlying fd and notifying try_read() and
     * try_write() when it is appropriate.
     */
    void run();

private:
    virtual void sigint_handler()
    {
        if (pub_sub_conn_.has_value())
        {
            pub_sub_conn_.value().get().shutdown(Expected<void, Error>());
        }
        if (req_res_conn_.has_value())
        {
            req_res_conn_.value().get().shutdown(Expected<void, Error>());
        }
    }

    static void timeout_handler()
    {
    }

    int signal_fd_ = -1;

    std::optional<std::reference_wrapper<pub_sub::Connection>> pub_sub_conn_ = std::nullopt;
    std::optional<std::reference_wrapper<req_res::Connection>> req_res_conn_ = std::nullopt;

    helpers::Epoll epoll_;
};
} // namespace seanerbus
