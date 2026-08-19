// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <functional>

namespace seanerbus::client::req_res
{
class Connection;
}

namespace seanerbus::backend::req_res
{

/**
 * Request/response backend Connection class.
 *
 * Implement this in terms of your req/res implementation to add
 * support for it to SeanerBUS
 */
class Connection
{
public:
    Connection() = default;

    virtual ~Connection() = default;

    Connection(Connection&) = delete;
    Connection(Connection&&) = delete;

    Connection& operator=(Connection&) = delete;
    Connection& operator=(Connection&&) = delete;

    /**
     * Returns a file descriptor which can be used to listen for new events using an
     * event loop or epoll, for example.
     *
     * This file descriptor should become readable, whenever something of interest happens.
     *
     * This behaviour can be achieved by using epoll() and giving out the epoll instance fd.
     *
     * See the DemoBUS backend for an example.
     */
    virtual int get_fd() const = 0;

    /**
     *
     * Whenever get_fd() becomes readable, the event loop SHALL call handle().
     */
    virtual void handle() = 0;

    /**
     * Request to shut down the backend.
     *
     * If err.ok(), then this is a clean shutdown (In case the application has finished).
     * If !err.ok(), then the Connection is shutdown due to an error.
     */
    virtual void shutdown(Expected<void, Error> err) = 0;

    /**
     * Send out a request with the backend
     *
     * @param message Request to Send
     * @param on_finish function to call when:
     *     1. A response has arrived. (with Expected(Message))
     *     2. Sending the request or getting the response resulted in an error (with
     * Expected(Error))
     *     3. The request was canceled (for excample due to shutdown) (with Expected(Error))
     */
    virtual void request(const msg::Message& message,
                         const std::function<void(client::req_res::Connection&,
                                                  Expected<msg::Message, Error>)>& on_finish) = 0;

    /**
     * Responds to an incoming request with a response.
     *
     * @param responding_to The request that we are responding to.
     * @param message The Response we are sending.
     * @param on_respond A callback to be called when:
     *      1. The response has been send succefully (with Expected())
     *      2. The response has not been send succefully (with Expected(Error))
     */
    virtual void respond_to(const msg::Message& responding_to, const msg::Message& message,
                            const std::function<void(client::req_res::Connection&,
                                                     Expected<void, Error>)>& on_respond) = 0;

    /**
     * Register a req/res endpoint under addr, listening for incoming requests.
     *
     * @param addr The Address to listen on.
     * @param on_request A callback to be called when:
     *       1. Registering the endpoint failed (with Expected(Error))
     *       2. Receiving a request failed (with Expected(Error))
     *       3. An incoming request got received (with Expected(Message))
     */
    virtual void
    register_endpoint(const msg::Address& addr,
                      const std::function<void(seanerbus::client::req_res::Connection&,
                                               Expected<msg::Message, Error> msg)>& on_request) = 0;
};
}; // namespace seanerbus::backend::req_res
