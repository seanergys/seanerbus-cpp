// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/backend/seanerbroker/buffer.hpp>
#include <seanerbus/backend/seanerbroker/message.hpp>
#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/epoll.hpp>
#include <seanerbus/helpers/noexcept.hpp>

#include <mutex>
#include <optional>
#include <queue>
#include <regex>
#include <utility>

#include <capnp/serialize.h>
#include <fmt/format.h>
#include <sys/eventfd.h>
extern "C"

{
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
}

namespace seanerbus::backend::seanerbroker
{
/**
 * Class that handles framing in the SeanerBroker backend.
 *
 * For incoming messages, it reads the possibly fragmented incoming data and constructs individual
 * messages from it.
 *
 * For outgoing messages, it handles chunk-wise sending of the outgoing messages.
 */
class BufferedStream
{
public:
    /**
     * Connects to the SeanerBroker at endpoint.
     *
     * @param endpoint The endpoint to connect to
     * @param conn A reference to the frontend Connection
     */
    BufferedStream(const std::string& endpoint, client::Connection& conn)
    : epoll_(helpers::Epoll::create_instance().unwrap_ok()), conn_(conn), eventfd_(eventfd(0, 0))
    {

        const std::regex regex(R"(seanerbroker://([^:]+):(\d+))");
        std::smatch match;

        if (!std::regex_match(endpoint, match, regex))
        {
            throw std::runtime_error(fmt::format("Not a seanerbroker address: {}", endpoint));
        }

        const std::string address = match[1];
        const std::string port = match[2];

        struct addrinfo hints;
        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_flags = 0;
        hints.ai_protocol = 0;

        struct addrinfo* result = nullptr;
        struct addrinfo const* rp = nullptr;

        if (getaddrinfo(address.c_str(), port.c_str(), &hints, &result) != 0)
        {
            throw std::runtime_error("Could not resolve SeanerBUS address with getaddrinfo");
        }

        // TODO: this is all very very blocking, but this should hopefully be not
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

        epoll_.add_fd(fd_, EPOLLIN).unwrap_ok();
        epoll_.add_fd(eventfd_, EPOLLIN).unwrap_ok();
    }

    /**
     * Tries to read some more data from the connection
     *
     * Should be called when get_fd() becomes readable.
     */
    void try_read()
    {
        m_.lock();

        // NOLINTBEGIN(clang-analyzer-unix.BlockInCriticalSection)
        // This is non-blocking
        const int res = recv(fd_, read_buffer_.end(), read_buffer_.remaining_capacity(), 0);
        // NOLINTEND(clang-analyzer-unix.BlockInCriticalSection)

        // Receiving 0 bytes indicates that the connection has been closed
        if (res == 0)
        {
            if (!read_buffer_.is_empty())
            {
                m_.unlock();
                conn_.shutdown(Unexpected(Error("Connection shut down with data left to read!")));
                return;
            }

            m_.unlock();
            conn_.shutdown(Expected<void, Error>());
            return;
        }

        if (res == -1 && errno == EAGAIN)
        {
            m_.unlock();
            return;
        }

        if (res == -1)
        {
            m_.unlock();
            conn_.shutdown(Unexpected(Error(strerror(errno))));
            return;
        }

        auto buf_res = read_buffer_.advance(res);

        if (!buf_res.ok())
        {
            m_.unlock();
            conn_.shutdown(std::move(buf_res));
            return;
        }
        m_.unlock();
    }

    /**
     * This cancels all outstanding to be sent messages, by deleting them from the message queue
     * and notifying the callback waiting for the message to be sent that it has been canceled
     *
     * This is used during shutdown() if there are outstanding messages.
     */
    void flush_stream(Expected<void, Error> res)
    {
        m_.lock();

        if (res.ok())
        {
            while (!message_queue_.empty())
            {
                message_queue_.pop();
            }
        }
        else
        {
            auto err = res.unwrap_error();

            while (!message_queue_.empty())
            {
                auto local_err = err;

                auto front = message_queue_.front();
                message_queue_.pop();

                if (!res.ok())
                {
                    m_.unlock();
                    front.second(conn_, Unexpected(std::move(local_err)));
                    m_.lock();
                }
            }
        }
        m_.unlock();
    }

    /**
     * Trys to read a whole SeanerBroker message from the BufferedStream.
     *
     * Returns an optional that contains a SeanerBroker message if a whole message could be read
     * or nothing if no full message could be read yet.
     *
     * The default use case is to after get_fd() becomes readable, reading in some more data with
     * try_read() and then trying if a full message can be read with dequeue()
     */
    std::optional<backend::seanerbroker::Message> dequeue()
    {
        m_.lock();

        if (capnp::expectedSizeInWordsFromPrefix(
                kj::ArrayPtr(reinterpret_cast<capnp::word*>(read_buffer_.start()),
                             read_buffer_.available_bytes())) >
            (read_buffer_.available_bytes() / sizeof(capnp::word)))
        {
            m_.unlock();
            return {};
        }

        try
        {
            capnp::MallocMessageBuilder msg;

            auto ptr = kj::ArrayPtr(reinterpret_cast<capnp::word*>(read_buffer_.start()),
                                    read_buffer_.available_bytes() / sizeof(capnp::word));
            auto res = initMessageBuilderFromFlatArrayCopy(ptr, msg);

            ::Message::Reader rd = msg.getRoot<::Message>();

            auto message_size = (res.begin() - ptr.begin()) * sizeof(capnp::word);
            auto message = Message::from_msg(rd);

            // Cap'n'Proto knows how much bytes the message should have.
            // If the message is larger than the amount of bytes available, then we havent read
            // everythign yet
            if (message_size > read_buffer_.available_bytes())
            {
                m_.unlock();
                return {};
            }

            // TODO: Obvious optimization potential here. Only memmove once after we have read
            // all that stuff But what do we do with memory code that does not obviously
            // explode?
            //
            // we dont touch it.

            auto buf_res = read_buffer_.consume(message_size);

            if (!buf_res.ok())
            {
                m_.unlock();
                conn_.shutdown(std::move(buf_res));
                return {};
            }

            m_.unlock();
            return std::move(message);
        }
        catch (kj::Exception& e)
        {
            m_.unlock();
            conn_.shutdown(Unexpected(Error(e.getDescription().cStr())));
            return {};
        }

        m_.unlock();
        return {};
    }

    /**
     * Returns the file descriptor of the buffered stream.
     *
     * If it becomes readable, try_read() should be called, followed by dequeue() to check if a full
     * message was received.
     *
     * If it becomes writable and needs_to_write() is true, try_write() should be called.
     */
    int get_fd() const
    {
        return epoll_.epoll_fd();
    }

    void handle()
    {
        auto ev_res = epoll_.wait();

        if (!ev_res.ok())
        {
            auto err = ev_res.unwrap_error();

            if (err.get_error_code() == EAGAIN)
            {
                return;
            }

            conn_.shutdown(Unexpected(err));
            return;
        }
        auto ev = ev_res.unwrap_ok();

        if (!ev.has_value())
        {
            return;
        }

        auto fd = ev->data.fd;

        if (fd == eventfd_)
        {
            if (!message_queue_.empty())
            {
                epoll_.modify_fd(fd_, EPOLLIN | EPOLLOUT).unwrap_ok();
            }
            else
            {
                epoll_.modify_fd(fd_, EPOLLIN).unwrap_ok();
            }

            uint64_t rd = 0;
            read(ev->data.fd, &rd, sizeof(rd));
            return;
        }
        if (fd == fd_)
        {
            if (ev->events & EPOLLIN)
            {
                try_read();
            }
            else if (ev->events & EPOLLOUT)
            {
                try_write();
            }
        }
    }

    /**
     * Enqueues a Message for writing into the Message Queue
     *
     * @param msg The SeanerBroker message to be sent
     * @param on_send callback to be called when the message failed to sent
     */
    void
    enqueue(backend::seanerbroker::Message&& msg,
            const std::function<void(client::Connection&, Expected<msg::Message, Error>)>& on_send)
    {
        const std::lock_guard<std::mutex> g(m_);

        uint64_t sentinel = 1;
        write(eventfd_, &sentinel, sizeof(sentinel));
        message_queue_.emplace(std::move(msg), [on_send](auto& conn, auto err) {
            if (!err.ok())
            {
                on_send(conn, Unexpected(err.unwrap_error()));
            }
        });
    }

    /**
     * Enqueues a Message for writing into the Message Queue
     *
     * @param msg The SeanerBroker message to be sent
     * @param on_send callback to be called when the message was sent OR failed to sent
     */
    void enqueue(backend::seanerbroker::Message&& msg,
                 const std::function<void(client::Connection&, Expected<void, Error>)>& on_send)
    {
        const std::lock_guard<std::mutex> g(m_);

        uint64_t sentinel = 1;
        write(eventfd_, &sentinel, sizeof(sentinel));
        message_queue_.emplace(std::move(msg), on_send);
    }

private:
    /**
     * Tries to write some more data from the Message Queue
     */
    void try_write()
    {
        m_.lock();

        if (write_buffer_.is_empty())
        {
            if (!message_queue_.empty())
            {
                auto buf_res = write_buffer_.ingest(message_queue_.front().first.to_capnp_buf());

                if (!buf_res.ok())
                {
                    m_.unlock();
                    conn_.shutdown(std::move(buf_res));
                    return;
                }
            }
            else
            {
                m_.unlock();
                return;
            }
        }

        const int res = send(fd_, write_buffer_.start(), write_buffer_.available_bytes(), 0);

        if (res == -1 && errno == EAGAIN)
        {
            m_.unlock();
            return;
        }

        if (res == -1)
        {
            m_.unlock();
            throw std::system_error(errno, std::system_category());
        }

        auto buf_res = write_buffer_.consume(res);

        if (!buf_res.ok())
        {
            m_.unlock();
            conn_.shutdown(std::move(buf_res));
            return;
        }
        if (write_buffer_.is_empty())
        {
            if (!message_queue_.empty())
            {
                auto front = message_queue_.front();
                message_queue_.pop();

                m_.unlock();
                front.second(conn_, Expected<void, Error>());
                m_.lock();
            }
        }

        if (message_queue_.empty())
        {
            uint64_t sentinel = 1;
            write(eventfd_, &sentinel, sizeof(sentinel));
        }

        m_.unlock();
    }

    helpers::Epoll epoll_;
    Buffer read_buffer_, write_buffer_;
    bool in_shutdown_ = false;
    client::Connection& conn_;

    std::mutex m_;
    std::queue<std::pair<backend::seanerbroker::Message,
                         std::function<void(client::Connection&, Expected<void, Error>)>>>
        message_queue_;

    int fd_;
    int eventfd_;
};
} // namespace seanerbus::backend::seanerbroker
