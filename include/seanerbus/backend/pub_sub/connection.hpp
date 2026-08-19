// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <functional>

namespace seanerbus::client::pub_sub
{
class Connection;
}

namespace seanerbus::backend::pub_sub
{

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
     * file descriptor of this backend for watching it in an event loop.
     *
     * If anything of interest happens, then this file descriptor SHALL become
     * readable and the event-loop shall call handle()
     *
     * If your backend needs more file-descriptors watched or other events to be watched
     * besides readability. Use Epoll to build an adaptor.
     *
     * See the pub_sub::demobus::Connection as an example for that.
     */
    virtual int get_fd() const = 0;

    /**
     * If the get_fd() file descriptor becomes readable, the event-loop shall call handle().
     * This will try to read in further subscribed to messages or publish more outstanding messages,
     * depending on the implementation.
     */
    virtual void handle() = 0;

    /**
     * Backend call for publishing a payload.
     *
     * The backend does not need to wait for any attestation that the published value has been
     * received or consumed by the backend (if the backend supports such thing). It is allowed to
     * call on_publish as soon as the Message has left the backend.
     *
     * @param message Message to publish
     * @param on_publish callback called when:
     *     1. The message has been succesfully published (with Expected(void))
     *     2. Publishing failed (with Expected(Error)
     */
    virtual void publish(const msg::Message& message,
                         const std::function<void(client::pub_sub::Connection&,
                                                  Expected<void, Error>)>& on_publish) = 0;

    /**
     * Backend call for subscribing to some address.
     *
     * @param address The address to subscribe to
     * @param on_publish callback that is called when:
     *     1. Subscribing failed (with Expected(Error))
     *     2. A subscribed to message was received (with Expected(Message))
     */
    virtual void subscribe(
        const msg::Address& address,
        const std::function<void(client::pub_sub::Connection&, Expected<msg::Message, Error>)>&
            on_publish) = 0;

    /**
     * Call with which the frontend notifies the backend on its intention to shutdown the Connection
     *
     * @param err Denotes wether the Connection was shutdown normally (Expected(void)) or
     * abnormally(Expected(Error))
     */
    virtual void shutdown(Expected<void, Error> err) = 0;
};
}; // namespace seanerbus::backend::pub_sub
