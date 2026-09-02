// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <seanerbus/backend/demobus/buffer.hpp>
#include <seanerbus/backend/pub_sub/mock/connection.hpp>
#include <seanerbus/backend/req_res/mock/connection.hpp>
#include <seanerbus/client/connection.hpp>
#include <seanerbus/client/simple_event_loop.hpp>
#include <seanerbus/helpers/epoll.hpp>
#include <seanerbus/helpers/time_series.hpp>

#include <iostream>
#include <vector>

#include "seanerbus/msg/message.hpp"

extern "C"
{
#include <sys/eventfd.h>
}

TEST_CASE("Empty Buffer is empty")
{
    seanerbus::backend::demobus::Buffer buf;

    REQUIRE(buf.size() == 1024);
    REQUIRE(buf.start() == buf.end());
    REQUIRE(buf.remaining_capacity() == buf.size());
    REQUIRE(buf.available_bytes() == 0);
    REQUIRE(buf.is_empty());
    REQUIRE(!buf.consume(1).ok());
}

TEST_CASE("Buffer.grow() works")
{
    seanerbus::backend::demobus::Buffer buf;

    auto initial_size = buf.size();

    while (initial_size < MAX_BUFFER_SIZE)
    {
        REQUIRE(buf.grow().ok());
        initial_size *= 2;

        REQUIRE(buf.size() == initial_size);
    }

    REQUIRE(!buf.grow().ok());
}

TEST_CASE("Buffer.ingest() works")
{
    std::vector<std::byte> vec(2);

    seanerbus::backend::demobus::Buffer buf;

    REQUIRE(buf.ingest(vec).ok());

    REQUIRE(buf.size() == 1024);

    REQUIRE(buf.available_bytes() == 2);

    REQUIRE(buf.remaining_capacity() == (buf.size() - buf.available_bytes()));

    REQUIRE(!buf.is_empty());
    REQUIRE_NOTHROW(buf.consume(2));

    REQUIRE(!buf.consume(1).ok());
}

TEST_CASE("Can construct mockplane")
{
    seanerbus::client::pub_sub::Connection mock("mock://");

    mock.get_fd();
}

TEST_CASE("Buffer.ingest(1025) works")
{
    std::vector<std::byte> vec(1025);

    seanerbus::backend::demobus::Buffer buf;

    REQUIRE(buf.ingest(vec).ok());

    REQUIRE(buf.size() == 2048);

    REQUIRE(buf.available_bytes() == 1025);

    REQUIRE(buf.remaining_capacity() == (buf.size() - buf.available_bytes()));

    REQUIRE(!buf.is_empty());
    REQUIRE_NOTHROW(buf.consume(1025));

    REQUIRE(!buf.consume(1).ok());
}

TEST_CASE("Buffer.advance(1025) works")
{
    seanerbus::backend::demobus::Buffer buf;

    REQUIRE(buf.advance(1025).ok());

    REQUIRE(buf.size() == 2048);

    REQUIRE(buf.available_bytes() == 1025);

    REQUIRE(buf.remaining_capacity() == (buf.size() - buf.available_bytes()));

    REQUIRE(!buf.is_empty());
    REQUIRE_NOTHROW(buf.consume(1025));

    REQUIRE(!buf.consume(1).ok());
}

TEST_CASE("Buffer.consume() works")
{
    seanerbus::backend::demobus::Buffer buf;

    REQUIRE(buf.advance(1025).ok());

    for (int i = 1025; i > 128; i -= 128)
    {
        REQUIRE(buf.consume(128).ok());

        REQUIRE(buf.size() == 2048);

        REQUIRE(buf.available_bytes() == i - 128);

        REQUIRE(buf.remaining_capacity() == 2048 - i + 128);
    }

    REQUIRE(!buf.consume(200).ok());
}

TEST_CASE("Epoll construct works")
{
    auto res = seanerbus::helpers::Epoll::create_instance();

    REQUIRE(res.ok());

    auto epoll_ = res.unwrap_ok();

    auto epoll_res = epoll_.wait();

    REQUIRE(epoll_res.ok());

    REQUIRE(!epoll_res.unwrap_ok().has_value());

    int fd = eventfd(10, 0);

    REQUIRE(fd != -1);

    REQUIRE_NOTHROW(epoll_.add_fd(fd, EPOLLIN).unwrap_ok());

    auto wait_res = epoll_.wait().unwrap_ok();

    REQUIRE(wait_res.has_value());

    REQUIRE(wait_res->events & EPOLLIN);
    REQUIRE(wait_res->data.fd == fd);

    wait_res = epoll_.wait_blocking().unwrap_ok();

    REQUIRE(wait_res.has_value());

    REQUIRE(wait_res->events & EPOLLIN);
    REQUIRE(wait_res->data.fd == fd);
}

TEST_CASE("publish_time_value works")
{
    seanerbus::client::pub_sub::Connection mock("mock://");

    reinterpret_cast<seanerbus::backend::pub_sub::mock::Connection&>(mock.get_backend())
        .register_pub_verifier([](auto& conn, auto& msg, auto func) {
            REQUIRE(msg.address().u_.upper == 100);
            REQUIRE(msg.address().u_.lower == 10);
            auto msg_rd_res = seanerbus::msg::MessageReader<TimeValueV1>::from_msg(msg);
            if (!msg_rd_res.ok())
            {
                conn.shutdown(seanerbus::Unexpected(msg_rd_res.unwrap_error()));
            }

            auto msg_rd = msg_rd_res.unwrap_ok();

            REQUIRE(msg_rd.reader().getTime() == 1);
            REQUIRE(msg_rd.reader().getValue() == 2);

            std::cerr << "Got a message!";
            func(conn, seanerbus::Expected<void, seanerbus::Error>());
            conn.shutdown();
        });

    seanerbus::time_series::publish_time_value(mock, seanerbus::msg::Address(100, 10), 1, 2,
                                               [](auto& conn, auto err) {
                                                   err.unwrap_ok();
                                                   conn.shutdown();
                                               });
    seanerbus::client::SimpleEventLoop sl;

    sl.register_pub_sub_connection(mock);
    sl.run();

    REQUIRE(mock.result().ok());
}
