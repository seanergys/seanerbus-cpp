// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <seanerbus/backend/demobus/buffer.hpp>
#include <seanerbus/client/connection.hpp>
#include <seanerbus/client/simple_event_loop.hpp>
#include <seanerbus/helpers/epoll.hpp>
#include <seanerbus/helpers/time_series.hpp>
#include <seanerbus/msg/message.hpp>

#include <thread>

extern "C"
{
#include <sys/eventfd.h>
}

class TwoPartyHelper
{

public:
    TwoPartyHelper(std::function<void(seanerbus::client::Connection& conn)> party1,
                   std::function<void(seanerbus::client::Connection& conn)> party2)
    : party1(party1), party2(party2)
    {
    }

    void run()
    {
        std::thread t1(runner, party1);
        sleep(1);
        std::thread t2(runner, party2);

        t1.join();
        t2.join();
    }

    static void runner(std::function<void(seanerbus::client::Connection& conn)> party)
    {
        seanerbus::client::Connection mock("demobus://localhost:5398", "demobus://localhost:5398");
        party(mock);

        seanerbus::client::SimpleEventLoop sl(mock);

        sl.run();

        if (!mock.result().ok())
        {
            std::cerr << "Connection failed: " << mock.result().get_error().what() << std::endl;
        }
        REQUIRE(mock.result().ok());
    }

private:
    std::function<void(seanerbus::client::Connection& conn)> party1, party2;
};

TEST_CASE("publish_time_value works")
{

    TwoPartyHelper hl(
        [](auto& conn) {
            conn.subscribe(seanerbus::msg::Address(100, 10), [](auto& conn, auto err) {
                REQUIRE(err.ok());

                auto msg = err.unwrap_ok();

                REQUIRE(msg.payload_type() == MessageTypes::TIME_VALUE_V1);

                auto rd = seanerbus::msg::MessageReader<TimeValueV1>::from_msg(msg).unwrap_ok();

                REQUIRE(rd.reader().getTime() == 1);
                REQUIRE(rd.reader().getValue() == 2);
                conn.shutdown();
            });
        },
        [](auto& conn) {
            seanerbus::time_series::publish_time_value(conn, seanerbus::msg::Address(100, 10), 1, 2,
                                                       [](auto& conn, auto err) {
                                                           err.unwrap_ok();
                                                           conn.shutdown();
                                                       });
        });

    hl.run();
}

TEST_CASE("req/res works")
{
    TwoPartyHelper hl(
        [](auto& conn) {
            conn.register_endpoint(seanerbus::msg::Address(100, 100), [](auto& conn, auto res) {
                REQUIRE(res.ok());

                auto msg = res.unwrap_ok();

                REQUIRE(msg.payload_type() == HelloWorldReqV1::TYPE);

                auto rd = seanerbus::msg::MessageReader<HelloWorldReqV1>::from_msg(msg).unwrap_ok();

                auto bd = seanerbus::msg::MessageBuilder<HelloWorldResV1>();

                bd.builder().setMsg(std::string("Thank you for your \"") +
                                    rd.reader().getMsg().cStr() + std::string("\""));

                REQUIRE(std::string(rd.reader().getMsg().cStr()) == "Hello World");

                conn.respond_to(msg, bd.to_message(msg.address()),
                                [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
            });
        },
        [](auto& conn) {
            seanerbus::msg::MessageBuilder<HelloWorldReqV1> bd;

            bd.builder().setMsg("Hello World");

            conn.request(bd.to_message(seanerbus::msg::Address(100, 100)), [](auto& conn,
                                                                              auto res) {
                REQUIRE(res.ok());
                auto msg = std::move(res.unwrap_ok());

                REQUIRE(msg.payload_type() == HelloWorldResV1::TYPE);

                auto rd = seanerbus::msg::MessageReader<HelloWorldResV1>::from_msg(msg).unwrap_ok();

                REQUIRE(std::string(rd.reader().getMsg().cStr()) ==
                        "Thank you for your \"Hello World\"");
                conn.shutdown();
            });
        });

    hl.run();
}

TEST_CASE("req without res fails")
{
    seanerbus::msg::MessageBuilder<HelloWorldReqV1> bd;

    bd.builder().setMsg("Hello World");

    seanerbus::client::Connection conn("demobus://localhost:5398", "demobus://localhost:5398");

    conn.request(bd.to_message(seanerbus::msg::Address()), [](auto& conn, auto res) {
        REQUIRE(res.ok());
        auto msg = std::move(res.unwrap_ok());

        REQUIRE(msg.payload_type() == HelloWorldResV1::TYPE);

        auto rd = seanerbus::msg::MessageReader<HelloWorldResV1>::from_msg(msg).unwrap_ok();

        REQUIRE(std::string(rd.reader().getMsg().cStr()) == "Thank you for your \"Hello World\"");
        conn.shutdown();
    });
    seanerbus::client::SimpleEventLoop sl(conn);

    sl.run();
    REQUIRE(!conn.result().ok());
}
