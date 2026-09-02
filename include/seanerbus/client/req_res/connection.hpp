// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <functional>
#include <memory>
#include <string>

#include <capnp/serialize.h>
#include <kj/exception.h>
#include <seanerbus/msg/msg.capnp.h>

#include "seanerbus/client/connection.hpp"

extern "C"
{
#include <fcntl.h>
#include <netdb.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
}

namespace seanerbus::backend::req_res
{
class Connection;
}

namespace seanerbus::client::req_res
{

class Connection;

/**
 * A single connection to the data-plane.
 *
 * One program can hold multiple independent connections to the same data-plane.
 */
class Connection : public seanerbus::client::Connection
{
public:
    /**
     * Creates a new connection to the data-plane.
     *
     * @param endpoint The req/res endpoint to connect to (e.g. "demobus://localhost:5398")
     */
    Connection(const std::string& endpoint);

    ~Connection() override;

    Connection(Connection&) = delete;
    Connection(Connection&&) = delete;

    Connection& operator=(Connection&) = delete;
    Connection& operator=(Connection&&) = delete;

    /**
     * Send a request to address with the given payload.
     *
     * @param msg The request to send
     * @param on_finish callback that is called when:
     *    1. Sending the request failed (with Expected(Error))
     *    2. Receiving the resposne failed (with Expected(Error))
     *    3. The request was canceled because the connection has been shutdown (with
     * Expected(Error))
     *    4. A response was succesfully received (with Expected(Message))
     */
    void request(const msg::Message& message,
                 const std::function<void(Connection&, Expected<msg::Message, Error>)>& on_finish);

    /**
     * Takes an incoming request and responds to it with payload.
     *
     * @param responding_to The request message that we are responding to
     * @param msg  The response message.
     * @param on_respond The callback called when:
     *     1. Sending the response failed (with Expected(Error))
     *     2. Sending the response succeeded (with Expected(void))
     *
     */
    void respond_to(const msg::Message& responding_to, const msg::Message& msg,
                    const std::function<void(Connection&, Expected<void, Error>)>& on_respond =
                        default_completion_action);

    /**
     * Registers a req/res service at address addr.
     *
     * @param address The address to register the request service to.
     * @param on_request callback that is called when:
     *     1. Setting up the endpoint failed (with Expected(Error))
     *     2. An incoming request was receied (with Expected(Message)
     */
    void register_endpoint(
        const msg::Address& address,
        const std::function<void(Connection&, Expected<msg::Message, Error> msg)>& on_request);

    /******************************************
     * INTERFACE TOWARDS THE EVENT EVENT LOOP *
     *****************************************/

    /**
     * When the file descriptor returned by get_fd() becomes readable, the Connection has pending
     * messages and the event-loop should call handle
     */
    void handle() override;

    /**
     * Shuts down the connection, signalling to the event-loop that it should not longer watch this
     * connection.
     * If there are unanswered requests, they are canceled by the Connection by calling the
     * request-response callback with an Error("Canceled because of shutdown").
     *
     * @param res Used to indicate wether the Connection was shutdown normally or abnormally.
     */
    void shutdown(Expected<void, Error> res = Expected<void, Error>()) override;

    /**
     * For testing purposes, allow the user to retrieve a reference
     * to the pub/sub and req/res backends.
     */
    backend::req_res::Connection& get_backend();

private:
    std::unique_ptr<backend::req_res::Connection> conn_;
};
} // namespace seanerbus::client::req_res
