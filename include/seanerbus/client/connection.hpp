// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once
#include <seanerbus/client/buffer.hpp>
#include <seanerbus/internal/error_payload.hpp>
#include <seanerbus/internal/message.hpp>

#include <functional>
#include <map>
#include <queue>
#include <stdexcept>
#include <string>
#include <system_error>
#include <tuple>
#include <utility>
#include <vector>

#include <capnp/serialize.h>
#include <kj/exception.h>
#include <seanerbus/internal/internal.capnp.h>

extern "C"
{
#include <fcntl.h>
#include <netdb.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
}

namespace seanerbus::client
{

/**
 * An error type which signals whether the requested operation failed or succeeded.
 */
class ConnectionError
{
public:
    /**
     * Make an "OK" ConnectionError, signalling that everything succeeded.
     */
    static ConnectionError make_ok()
    {
        return { true, "" };
    }

    /**
     * Make an "ERROR" Connection, signalling that the operation failed.
     */
    static ConnectionError make_error(const std::string& err_str)
    {
        return { false, err_str };
    }

    /**
     * If the ConnectionError is ERROR, then throw its error message as a runtime_error.
     */
    void into_throw()
    {
        if (!ok)
        {
            throw std::runtime_error(err_str);
        }
    }

private:
    ConnectionError(bool state, std::string err_str) : ok(state), err_str(std::move(err_str))
    {
    }

    bool ok;
    std::string err_str;
};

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
     * By default, the server listens at localhost:5398.
     *
     * @param address The hostname to connect to (e.g. "localhost" or "10.23.31.12")
     * @param port The port to connect to (5398)
     */
    Connection(const std::string& address, const std::string& port)
    : on_fatal_error_(default_completion_action)
    {
        struct addrinfo hints;
        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_flags = 0;
        hints.ai_protocol = 0;

        struct addrinfo* result = nullptr;
        struct addrinfo* rp = nullptr;

        if (getaddrinfo(address.c_str(), port.c_str(), &hints, &result) != 0)
        {
            throw std::runtime_error("Could not resolve SeanerBUS address with getaddrinfo");
        }

        // TODO: this is all very very blocking, but I don't see the need to
        for (rp = result; rp != nullptr; rp = rp->ai_next)
        {
            fd_ = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
            if (fd_ == -1)
            {
                continue;
            }
            if (connect(fd_, rp->ai_addr, rp->ai_addrlen) != -1)
            {
                break;
            }
            close(fd_);
        }

        freeaddrinfo(result);

        if (rp == nullptr)
        {
            throw std::runtime_error("Could not open connection to SeanerBUS!");
        }

        fcntl(fd_, F_SETFL, O_NONBLOCK);
    }

    /**
     * Publish a single payload to the given address.
     *
     * @param publish_to Address to publish to
     * @param payload An encoded payload, as created by the C++ payload libraries to_capnp()
     * function.
     * @param on_publish void(Connection&, ConnectionError) callback that is called after the
     * message has been published. If no on_publish is given, this will throw if ConnectionError is
     * ERROR
     */
    void publish(const Address& publish_to,
                 const std::pair<uint64_t, std::vector<std::byte>>& payload,
                 const std::function<void(Connection&, ConnectionError)>& on_publish =
                     default_completion_action)
    {
        message_queue_.emplace(seanerbus::Message::publish(publish_to, payload), on_publish);
    }

    /**
     * Subscribe to messages published on the given address.
     * When the Connection receives a publish message for this address, it will call on_publish.
     *
     * The client  will start receiving message from the subscribed addresses immediately.
     *
     * @param subscribe_to Address to subscribe to
     * @param on_publish void(Connection&, Message) function that is called on receiving a
     * subscribed message.
     * @param on_subscribe void(Connection&, ConnectionError) function that is called after the
     * subscribe action, signalling either that it has failed or succeeded. The default action is to
     * throw an exception if the subscribe has failed.
     */
    void subscribe(const Address& subscribe_to,
                   const std::function<void(Connection&, Message)>& on_publish,
                   const std::function<void(Connection&, ConnectionError)>& on_subscribe =
                       default_completion_action)
    {
        message_queue_.emplace(seanerbus::Message::subscribe(subscribe_to), on_subscribe);

        sub_cbs_.emplace(std::piecewise_construct, std::forward_as_tuple(subscribe_to),
                         std::forward_as_tuple(on_publish));
    }

    /**
     * Send a request to address with the given payload.
     *
     * on_finish is called when the request is answered.
     *
     * on_request is called after the request has been sent.
     *
     * @param address The address to send the request to
     * @param payload The payload to send with the request
     * @param on_finish void(Connection&, Message) function that will receive the response to the
     * request.
     * @param on_request void(Connection&, ConnectionError) function that will be called after the
     * request has been sent. The default callback is to throw an exception if the request has
     * failed.
     */
    void request(const Address& address, const std::pair<uint64_t, std::vector<std::byte>>& payload,
                 const std::function<void(Connection&, Message)>& on_finish,
                 const std::function<void(Connection&, ConnectionError)>& on_request =
                     default_completion_action)
    {
        auto msg = seanerbus::Message::request(address, payload);
        message_queue_.emplace(msg, on_request);

        res_cbs_.emplace(std::piecewise_construct, std::forward_as_tuple(msg.matching_id),
                         std::forward_as_tuple(on_finish));
    }

    /**
     * Takes an incoming request and responds to it with payload.
     *
     * @param msg The msg to which we are responding.
     * @param payload The payload to send with the response.
     * @param on_respond void(Connection&, ConnectionError= function called after sending the
     * response. The default callback throws if sending the response failed.
     *
     */
    void respond_to(const Message& msg, const std::pair<uint64_t, std::vector<std::byte>>& payload,
                    const std::function<void(Connection&, ConnectionError)>& on_respond =
                        default_completion_action)
    {
        message_queue_.emplace(seanerbus::Message::response(msg, payload), on_respond);
    }

    /**
     * Registers a req/res service at address addr.
     *
     * When another communication partner on the data-plane makes a request to address, the
     * server will forward this to the client that has registered it.
     *
     * After the endpoint has been registered, on_register is called.
     * When a request to this endpoint is received on_request is called.
     *
     * @param addr The addr to register the request service to.
     * @param on_request void(Connection&, Message) callback that is called when a request is
     * received.
     * @param on_register void(Connection&, ConnectionError) callback that is called after
     * registering the endpoint. The default action is to throw an exception if ConnectionError is
     * ERROR.
     */
    void register_endpoint(const Address& addr,
                           const std::function<void(seanerbus::client::Connection&,
                                                    seanerbus::Message msg)>& on_request,
                           const std::function<void(Connection&, ConnectionError)>& on_register =
                               default_completion_action)
    {
        message_queue_.emplace(seanerbus::Message::register_endpoint(addr), on_register);

        req_cbs_.emplace(std::piecewise_construct, std::forward_as_tuple(addr),
                         std::forward_as_tuple(on_request));
    }

    /**
     * Tries to read some more data from the underlying connection.
     *
     * An event-loop monitoring this Connection should call Connection::try_read() everytime the
     * Connections fd is readable.
     *
     * If a full Message was received, the received message will be forwarded to the appropriate
     * callback.
     */
    void try_read()
    {
        int res = recv(fd_, read_buffer_.end(), read_buffer_.remaining_capacity(), 0);

        if (res == 0)
        {
            if (!read_buffer_.is_empty())
            {
                throw std::runtime_error("Connection shut down with data left to read!");
            }
            shutdown();
        }

        if (res == -1 && errno == EAGAIN)
        {
            return;
        }
        if (res == -1)
        {
            throw std::system_error(errno, std::system_category());
        }

        read_buffer_.advance(res);

        // TODO: This is probs fine for now, but in performance operation, we might give the
        // event loop of the application a chance to run inbetween.
        while (true)
        {
            if (capnp::expectedSizeInWordsFromPrefix(
                    kj::ArrayPtr(reinterpret_cast<capnp::word*>(read_buffer_.start()),
                                 read_buffer_.available_bytes())) <
                (read_buffer_.available_bytes() / sizeof(capnp::word)))
            {
                break;
            }

            try
            {
                auto res = Message::from_buf_capnp(
                    kj::ArrayPtr(reinterpret_cast<capnp::word*>(read_buffer_.start()),
                                 read_buffer_.available_bytes()));
                // Cap'n'Proto knows how much bytes the message should have.
                // If the message is larger than the amount of bytes available, then we havent read
                // everythign yet
                if (res.first > read_buffer_.available_bytes())
                {
                    break;
                }

                handle(res.second);

                // TODO: Obvious optimization potential here. Only memmove once after we have read
                // all that stuff But what do we do with memory code that does not obviously
                // explode?
                //
                // we dont touch it.
                read_buffer_.consume(res.first);
            }
            catch (kj::Exception& e)
            {
                poll_error(e.getDescription().cStr());
            }
        }
    }

    /**
     * Tries to write some more messages from the list of queued messages.
     *
     * An event-loop watching this Connection should call try_write if the underlying fd is writable
     * and Connection::needs_to_write() is true.
     *
     * This will call the appropiate completion callbacks.
     */
    void try_write()
    {
        if (write_buffer_.is_empty())
        {
            if (!message_queue_.empty())
            {
                write_buffer_.ingest(message_queue_.front().first.to_capnp_buf());
            }
            else
            {
                return;
            }
        }

        int res = send(fd_, write_buffer_.start(), write_buffer_.available_bytes(), 0);

        if (res == -1 && errno == EAGAIN)
        {
            return;
        }
        if (res == -1)
        {
            throw std::system_error(errno, std::system_category());
        }

        write_buffer_.consume(res);
        if (write_buffer_.is_empty())
        {
            if (!message_queue_.empty())
            {
                message_queue_.front().second(*this, ConnectionError::make_ok());
                message_queue_.pop();
            }
        }
    }

    /**
     * Returns the file descriptor associated with this connection.
     * This can then be passed into poll, for example.
     */
    int get_fd() const
    {
        return fd_;
    }

    /**
     * Indicates a fatal error in the underlying polling infrastructure
     */
    void poll_error(const std::string& what)
    {
        while (!message_queue_.empty())
        {
            message_queue_.front().second(*this, ConnectionError::make_error(what));
            message_queue_.pop();
        }

        on_fatal_error_(*this, ConnectionError::make_error(what));
    }

    Connection(Connection&) = delete;
    Connection(Connection&&) = delete;

    Connection& operator=(Connection&) = delete;
    Connection& operator=(Connection&&) = delete;

    ~Connection()
    {
        close(fd_);
    }

    /**
     * Signals back to the Connection that the user of the connection wants to shut it down.
     */
    void shutdown()
    {
        shutdown_ = true;
    }

    /**
     * Signals that this Connection has data to write.
     *
     * If this is true, the event-loop should check if the Connections fd is writable and if it is,
     * call try_write().
     */
    bool needs_to_write()
    {
        return !message_queue_.empty();
    }

    void reset_shutdown()
    {
        shutdown_ = false;
    }

    /**
     * Checks if the user of the connection has requested a shutdown.
     *
     * After calling try_read(), the event-loop code should check if shutdown was requested for this
     * Connection and handle it accordingly.
     */
    bool is_shutdown() const
    {
        return shutdown_;
    }

    void on_fatal_error(const std::function<void(Connection&, ConnectionError)>& on_err)
    {
        on_fatal_error_ = on_err;
    }

private:
    void handle(const seanerbus::Message& msg)
    {
        switch (msg.type)
        {
        case ::Message::MessageType::PUBLISH:
            sub_cbs_.at(msg.address)(*this, msg);
            break;
        case ::Message::MessageType::REQUEST:
            req_cbs_.at(msg.address)(*this, msg);
            break;
        case ::Message::MessageType::RESPONSE:
            res_cbs_.at(msg.matching_id)(*this, msg);
            break;
        case ::Message::MessageType::ERROR:
        {
            auto err = seanerbus::ErrorPayload::from_vec(msg.payload.second);
            throw std::runtime_error(err.str);
        }
        default:
            throw std::runtime_error("Unknown msg type!");
        }
    }

    static void default_completion_action(Connection& connection [[maybe_unused]],
                                          ConnectionError err)
    {
        err.into_throw();
    }

    int fd_ = -1;

    std::map<Address, std::function<void(Connection&, Message)>> sub_cbs_;
    std::map<Address, std::function<void(Connection&, Message)>> req_cbs_;
    std::map<uint64_t, std::function<void(Connection&, Message)>> res_cbs_;

    Buffer read_buffer_, write_buffer_;
    std::queue<std::pair<Message, std::function<void(Connection&, ConnectionError)>>>
        message_queue_;

    std::function<void(Connection&, ConnectionError)> on_fatal_error_;
    bool shutdown_ = false;
};
} // namespace seanerbus::client
