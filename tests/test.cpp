// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <seanerbus/backend/seanerbroker/buffer.hpp>
#include <seanerbus/client/connection.hpp>
#include <seanerbus/client/simple_event_loop.hpp>
#include <seanerbus/helpers/epoll.hpp>
#include <seanerbus/helpers/time_series.hpp>
#include <seanerbus/time/time.hpp>

#include <vector>

#include <seanerbus/c/message.h>

#include "seanerbus/msg/message.hpp"

extern "C"
{
#include <sys/eventfd.h>
}

TEST_CASE("Empty Buffer is empty")
{
    seanerbus::backend::seanerbroker::Buffer buf;

    REQUIRE(buf.size() == 1024);
    REQUIRE(buf.start() == buf.end());
    REQUIRE(buf.remaining_capacity() == buf.size());
    REQUIRE(buf.available_bytes() == 0);
    REQUIRE(buf.is_empty());
    REQUIRE(!buf.consume(1).ok());
}

TEST_CASE("Buffer.grow() works")
{
    seanerbus::backend::seanerbroker::Buffer buf;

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

    seanerbus::backend::seanerbroker::Buffer buf;

    REQUIRE(buf.ingest(vec).ok());

    REQUIRE(buf.size() == 1024);

    REQUIRE(buf.available_bytes() == 2);

    REQUIRE(buf.remaining_capacity() == (buf.size() - buf.available_bytes()));

    REQUIRE(!buf.is_empty());
    REQUIRE_NOTHROW(buf.consume(2));

    REQUIRE(!buf.consume(1).ok());
}

TEST_CASE("Buffer.ingest(1025) works")
{
    std::vector<std::byte> vec(1025);

    seanerbus::backend::seanerbroker::Buffer buf;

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
    seanerbus::backend::seanerbroker::Buffer buf;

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
    seanerbus::backend::seanerbroker::Buffer buf;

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

TEST_CASE("clock works")
{
    time_t test = 1337;

    auto tp = seanerbus::time::clock::from_time_t(test);
    REQUIRE(test == seanerbus::time::clock::to_time_t(tp));
    auto tp2 = seanerbus::time::clock::now();
    auto timenow = seanerbus::time::clock::to_time_t(tp2);
    std::cerr << ctime(&timenow);
}

TEST_CASE("History to_capnp/from_capnp (raw) works")
{

    seanerbus::time_series::History hist({ 0, 1, 2 }, { 3, 4, 5 });

    capnp::MallocMessageBuilder malloc_msg_;
    auto bd = malloc_msg_.initRoot<History>();
    hist.to_capnp(bd);
    auto res = capnp::messageToFlatArray(malloc_msg_);
    std::vector<std::byte> payload;
    payload.resize(res.size() * sizeof(capnp::word));
    memcpy(payload.data(), reinterpret_cast<const std::byte*>(res.begin()),
           res.size() * sizeof(capnp::word));

    capnp::MallocMessageBuilder malloc_msg2_;
    capnp::initMessageBuilderFromFlatArrayCopy(
        kj::ArrayPtr<const capnp::word>(reinterpret_cast<const capnp::word*>(payload.data()),
                                        payload.size() / sizeof(capnp::word)),
        malloc_msg2_);

    auto h2 = seanerbus::time_series::History(malloc_msg2_.getRoot<History>());

    REQUIRE(hist == h2);
}

TEST_CASE("History to_capnp/from_capnp (aggregate) works")
{

    seanerbus::time_series::Aggregate aggr(10.0, 20.0, 30.0, 40UL, 50.0, 60UL);
    seanerbus::time_series::History hist({ 0, 1, 2 }, { aggr });

    capnp::MallocMessageBuilder malloc_msg_;
    auto bd = malloc_msg_.initRoot<History>();
    hist.to_capnp(bd);
    auto res = capnp::messageToFlatArray(malloc_msg_);
    std::vector<std::byte> payload;
    payload.resize(res.size() * sizeof(capnp::word));
    memcpy(payload.data(), reinterpret_cast<const std::byte*>(res.begin()),
           res.size() * sizeof(capnp::word));

    capnp::MallocMessageBuilder malloc_msg2_;
    capnp::initMessageBuilderFromFlatArrayCopy(
        kj::ArrayPtr<const capnp::word>(reinterpret_cast<const capnp::word*>(payload.data()),
                                        payload.size() / sizeof(capnp::word)),
        malloc_msg2_);

    auto h2 = seanerbus::time_series::History(malloc_msg2_.getRoot<History>());

    REQUIRE(hist == h2);
}

TEST_CASE("GetResV1 works between C/C++")
{

    seanerbus::msg::MessageBuilder<GetResV1> bd;

    bd.builder().setTime(2026.0);
    bd.builder().setValue(42);

    auto msg = bd.to_message(seanerbus::msg::Entity());

    auto* c_msg = seanerbus_message_from_class_message(msg);

    seanerbus_GetResV1_reader_t* reader = nullptr;
    seanerbus_error_t* err = nullptr;
    REQUIRE(seanerbus_message_as_GetResV1_reader(c_msg, &reader, &err) == SEANERBUS_STATUS_OK);

    REQUIRE(seanerbus_GetResV1_get_Time(reader) == 2026.0);
    REQUIRE(seanerbus_GetResV1_get_Value(reader) == 42);
}
