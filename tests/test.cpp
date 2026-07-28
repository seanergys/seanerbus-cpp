// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <seanerbus/client/buffer.hpp>
#include <seanerbus/client/connection.hpp>
#include <seanerbus/client/simple_event_loop.hpp>
#include <seanerbus/internal/message.hpp>

#include <vector>

TEST_CASE("Empty Buffer is empty")
{
    seanerbus::client::Buffer buf;

    REQUIRE(buf.size() == 1024);
    REQUIRE(buf.start() == buf.end());
    REQUIRE(buf.remaining_capacity() == buf.size());
    REQUIRE(buf.available_bytes() == 0);
    REQUIRE(buf.is_empty());
    REQUIRE_THROWS(buf.consume(1));
}

TEST_CASE("Buffer.grow() works")
{
    seanerbus::client::Buffer buf;

    auto initial_size = buf.size();

    while (initial_size < MAX_BUFFER_SIZE)
    {
        buf.grow();
        initial_size *= 2;

        REQUIRE(buf.size() == initial_size);
    }

    REQUIRE_THROWS(buf.grow());
}

TEST_CASE("Buffer.ingest() works")
{
    std::vector<std::byte> vec(2);

    seanerbus::client::Buffer buf;

    buf.ingest(vec);

    REQUIRE(buf.size() == 1024);

    REQUIRE(buf.available_bytes() == 2);

    REQUIRE(buf.remaining_capacity() == (buf.size() - buf.available_bytes()));

    REQUIRE(!buf.is_empty());
    REQUIRE_NOTHROW(buf.consume(2));

    REQUIRE_THROWS(buf.consume(1));
}

TEST_CASE("Buffer.ingest(1025) works")
{
    std::vector<std::byte> vec(1025);

    seanerbus::client::Buffer buf;

    buf.ingest(vec);

    REQUIRE(buf.size() == 2048);

    REQUIRE(buf.available_bytes() == 1025);

    REQUIRE(buf.remaining_capacity() == (buf.size() - buf.available_bytes()));

    REQUIRE(!buf.is_empty());
    REQUIRE_NOTHROW(buf.consume(1025));

    REQUIRE_THROWS(buf.consume(1));
}

TEST_CASE("Buffer.advance(1025) works")
{
    seanerbus::client::Buffer buf;

    buf.advance(1025);

    REQUIRE(buf.size() == 2048);

    REQUIRE(buf.available_bytes() == 1025);

    REQUIRE(buf.remaining_capacity() == (buf.size() - buf.available_bytes()));

    REQUIRE(!buf.is_empty());
    REQUIRE_NOTHROW(buf.consume(1025));

    REQUIRE_THROWS(buf.consume(1));
}

TEST_CASE("Buffer.consume() works")
{
    seanerbus::client::Buffer buf;

    buf.advance(1025);

    for (int i = 1025; i > 128; i -= 128)
    {
        buf.consume(128);

        REQUIRE(buf.size() == 2048);

        REQUIRE(buf.available_bytes() == i - 128);

        REQUIRE(buf.remaining_capacity() == 2048 - i + 128);
    }

    REQUIRE_THROWS(buf.consume(200));
}
