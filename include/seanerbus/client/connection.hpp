// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/backend/helper.hpp>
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
    Connection(const std::string& pub_sub_endpoint, const std::string& req_res_endpoint);

    ~Connection() = default;

    Connection(Connection&) = delete;
    Connection(Connection&&) = delete;

    Connection& operator=(Connection&) = delete;
    Connection& operator=(Connection&&) = delete;

    /*******************************
     * PUB/SUB                     *
     * ****************************/

    /**
     * Publish a single payload to the given address.
     *
     * @param msg Message to publish
     * @param on_publish callback that is called when
     *     1. The Message has been succesfully published (with Expected(void))
     *     2. Publishing failed (with Expected(Error))
     */
    void publish(const msg::Message& msg,
                 const std::function<void(Connection&, Expected<void, Error>)>& on_publish =
                     default_completion_action);

    /**
     * Subscribe to messages published on the given address.
     * When the Connection receives a publish message for this address, it will call on_publish.
     *
     * The client  will start receiving message from the subscribed addresses immediately.
     *
     * @param address Address to subscribe to
     * @param on_publish callback that is called when:
     *      1. subscribing failed (with Expected(Error))
     *      2. A subscribed message for address was received (with Expected(Error))
     */
    void
    subscribe(const msg::Address& address,
              const std::function<void(Connection&, Expected<msg::Message, Error>)>& on_publish);

    /*******************************
     * REQ/RES                     *
     * ****************************/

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
    void handle();

    /**
     * Shuts down the connection, signalling to the event-loop that it should not longer watch this
     * connection.
     * If there are unanswered requests, they are canceled by the Connection by calling the
     * request-response callback with an Error("Canceled because of shutdown").
     *
     * @param res Used to indicate wether the Connection was shutdown normally or abnormally.
     */
    void shutdown(Expected<void, Error> res = Expected<void, Error>());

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

    /**
     * For testing purposes, allow the user to retrieve a reference
     * to the pub/sub and req/res backends.
     */
    backend::pub_sub::Connection& get_pub_sub_backend();

    /**
     * For testing purposes, allow the user to retrieve a reference
     * to the pub/sub and req/res backends.
     */
    backend::req_res::Connection& get_req_res_backend();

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

    helpers::Epoll epoll_;
    int eventfd_;
    std::optional<Expected<void, Error>> res_ = std::nullopt;

    std::unique_ptr<backend::pub_sub::Connection> pub_sub_conn_;
    std::unique_ptr<backend::req_res::Connection> req_res_conn_;
    bool in_shutdown_ = false;
};
} // namespace seanerbus::client
