// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <functional>
#include <memory>
#include <optional>
#include <string>

#include <capnp/serialize.h>
#include <kj/exception.h>
#include <seanerbus/msg/msg.capnp.h>

extern "C"
{
#include <fcntl.h>
#include <netdb.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
}

namespace seanerbus::backend::pub_sub
{
class Connection;
}

namespace seanerbus::client::pub_sub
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
     * @param endpoint The pub/sub endpoint to connect to (e.g. "demobus://localhost:5398")
     */
    Connection(const std::string& endpoint);

    ~Connection() override;

    Connection(Connection&) = delete;
    Connection(Connection&&) = delete;

    Connection& operator=(Connection&) = delete;
    Connection& operator=(Connection&&) = delete;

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
    backend::pub_sub::Connection& get_backend();

private:
    std::unique_ptr<backend::pub_sub::Connection> conn_;
};
} // namespace seanerbus::client::pub_sub
