// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
//  SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <seanerbus/backend/demobus/buffer.hpp>
#include <seanerbus/client/connection.hpp>
#include <seanerbus/client/simple_event_loop.hpp>
#include <seanerbus/helpers/epoll.hpp>
#include <seanerbus/helpers/time_series.hpp>
#include <seanerbus/msg/message.hpp>

#include <thread>

#include "seanerbus/helpers/resolve.hpp"
#include "seanerbus/msg/msg.capnp.h"
#include "seanerbus/time/time.hpp"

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

                REQUIRE(seanerbus::time::clock::to_time_t(seanerbus::time::clock::time_point(
                            std::chrono::nanoseconds(rd.reader().getTime()))) == 100);
                REQUIRE(rd.reader().getValue() == 2);
                conn.shutdown();
            });
        },
        [](auto& conn) {
            seanerbus::time_series::publish_time_value(conn, seanerbus::msg::Address(100, 10),
                                                       seanerbus::time::clock::from_time_t(100), 2,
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
        REQUIRE(!res.ok());
        conn.shutdown(seanerbus::Unexpected(res.unwrap_error()));
    });
    seanerbus::client::SimpleEventLoop sl(conn);

    sl.run();
    REQUIRE(!conn.result().ok());
}

TEST_CASE("resolve works")
{
    TwoPartyHelper hl(
        [](auto& conn) {
            conn.register_endpoint(seanerbus::msg::Address::locator(), [](auto& conn, auto res) {
                REQUIRE(res.ok());

                auto msg = res.unwrap_ok();

                REQUIRE(msg.payload_type() == ResolveReqV1::TYPE);

                auto rd = seanerbus::msg::MessageReader<ResolveReqV1>::from_msg(msg).unwrap_ok();

                REQUIRE(std::string(rd.reader().getAttributes()[0].getKey().cStr()) == "foo");
                REQUIRE(std::string(rd.reader().getAttributes()[0].getValue().cStr()) == "bar");

                auto bd = seanerbus::msg::MessageBuilder<ResolveResV1>();

                seanerbus::msg::Address addr(0xf00, 0xba5);
                bd.builder().initMatchingInterfaces(1);
                bd.builder().getMatchingInterfaces()[0].setUpper(addr.u_.upper);
                bd.builder().getMatchingInterfaces()[0].setLower(addr.u_.lower);

                conn.respond_to(msg, bd.to_message(msg.address()),
                                [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
            });
        },
        [](auto& conn) {
            std::map<std::string, std::string> name = { { "foo", "bar" } };
            seanerbus::resolve::resolve(conn, name, [](auto& conn, auto res) {
                REQUIRE(res.ok());
                auto addrs = res.unwrap_ok();
                REQUIRE(addrs.size() == 1);
                REQUIRE(addrs[0] == seanerbus::msg::Address(0xf00, 0xba5));
                conn.shutdown();
            });
        });

    hl.run();
}

TEST_CASE("reverse resolve works")
{
    TwoPartyHelper hl(
        [](auto& conn) {
            conn.register_endpoint(seanerbus::msg::Address::locator(), [](auto& conn, auto res) {
                REQUIRE(res.ok());

                auto msg = res.unwrap_ok();

                REQUIRE(msg.payload_type() == ReverseResolveReqV1::TYPE);

                auto rd =
                    seanerbus::msg::MessageReader<ReverseResolveReqV1>::from_msg(msg).unwrap_ok();

                auto addr = seanerbus::msg::Address(0xf00, 0xba5);

                REQUIRE(rd.reader().getAddress().getUpper() == addr.u_.upper);
                REQUIRE(rd.reader().getAddress().getLower() == addr.u_.lower);
                auto bd = seanerbus::msg::MessageBuilder<ReverseResolveResV1>();

                bd.builder().initName(1);
                bd.builder().getName()[0].setKey("foo");
                bd.builder().getName()[0].setValue("bar");

                conn.respond_to(msg, bd.to_message(msg.address()),
                                [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
            });
        },
        [](auto& conn) {
            seanerbus::resolve::reverse_resolve(
                conn, seanerbus::msg::Address(0xf00, 0xba5), [](auto& conn, auto res) {
                    REQUIRE(res.ok());
                    auto addrs = res.unwrap_ok();
                    REQUIRE(addrs.size() == 1);
                    std::map<std::string, std::string> name = { { "foo", "bar" } };
                    REQUIRE(addrs == name);
                    conn.shutdown();
                });
        });

    hl.run();
}

TEST_CASE("register resolve works")
{
    TwoPartyHelper hl(
        [](auto& conn) {
            conn.register_endpoint(seanerbus::msg::Address::locator(), [](auto& conn, auto res) {
                REQUIRE(res.ok());

                auto msg = res.unwrap_ok();

                REQUIRE(msg.payload_type() == RegisterResolveReqV1::TYPE);

                auto rd =
                    seanerbus::msg::MessageReader<RegisterResolveReqV1>::from_msg(msg).unwrap_ok();

                auto addr = seanerbus::msg::Address(0xf00, 0xba5);

                REQUIRE(rd.reader().getAddress().getUpper() == addr.u_.upper);
                REQUIRE(rd.reader().getAddress().getLower() == addr.u_.lower);
                REQUIRE(std::string(rd.reader().getName()[0].getKey().cStr()) == "foo");
                REQUIRE(std::string(rd.reader().getName()[0].getValue().cStr()) == "bar");
                auto bd = seanerbus::msg::MessageBuilder<ErrorResV1>();

                bd.builder().setErrorCode(0);
                conn.respond_to(msg, bd.to_message(msg.address()),
                                [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
            });
        },
        [](auto& conn) {
            seanerbus::resolve::register_resolve(conn, { { "foo", "bar" } },
                                                 seanerbus::msg::Address(0xf00, 0xba5),
                                                 [](auto& conn, auto res) {
                                                     REQUIRE(res.ok());
                                                     conn.shutdown();
                                                 });
        });

    hl.run();
}

TEST_CASE("register resolve works when errors")
{
    TwoPartyHelper hl(
        [](auto& conn) {
            conn.register_endpoint(seanerbus::msg::Address::locator(), [](auto& conn, auto res) {
                REQUIRE(res.ok());

                auto msg = res.unwrap_ok();

                REQUIRE(msg.payload_type() == RegisterResolveReqV1::TYPE);

                auto rd =
                    seanerbus::msg::MessageReader<RegisterResolveReqV1>::from_msg(msg).unwrap_ok();

                auto addr = seanerbus::msg::Address(0xf00, 0xba5);

                REQUIRE(rd.reader().getAddress().getUpper() == addr.u_.upper);
                REQUIRE(rd.reader().getAddress().getLower() == addr.u_.lower);
                REQUIRE(std::string(rd.reader().getName()[0].getKey().cStr()) == "foo");
                REQUIRE(std::string(rd.reader().getName()[0].getValue().cStr()) == "bar");
                auto bd = seanerbus::msg::MessageBuilder<ErrorResV1>();

                bd.builder().setErrorCode(1);
                bd.builder().setWhat("Test failure!");
                conn.respond_to(msg, bd.to_message(msg.address()),
                                [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
            });
        },
        [](auto& conn) {
            seanerbus::resolve::register_resolve(
                conn, { { "foo", "bar" } }, seanerbus::msg::Address(0xf00, 0xba5),
                [](auto& conn, auto res) {
                    REQUIRE(!res.ok());

                    REQUIRE(std::string(res.unwrap_error().what()) == "Test failure!");
                    conn.shutdown();
                });
        });

    hl.run();
}

TEST_CASE("unregister resolve works")
{
    TwoPartyHelper hl(
        [](auto& conn) {
            conn.register_endpoint(seanerbus::msg::Address::locator(), [](auto& conn, auto res) {
                REQUIRE(res.ok());

                auto msg = res.unwrap_ok();

                REQUIRE(msg.payload_type() == UnregisterResolveReqV1::TYPE);

                auto rd = seanerbus::msg::MessageReader<UnregisterResolveReqV1>::from_msg(msg)
                              .unwrap_ok();

                auto addr = seanerbus::msg::Address(0xf00, 0xba5);

                REQUIRE(rd.reader().getAddress().getUpper() == addr.u_.upper);
                REQUIRE(rd.reader().getAddress().getLower() == addr.u_.lower);
                auto bd = seanerbus::msg::MessageBuilder<ErrorResV1>();

                bd.builder().setErrorCode(0);
                conn.respond_to(msg, bd.to_message(msg.address()),
                                [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
            });
        },
        [](auto& conn) {
            seanerbus::resolve::unregister_resolve(conn, seanerbus::msg::Address(0xf00, 0xba5),
                                                   [](auto& conn, auto res) {
                                                       REQUIRE(res.ok());
                                                       conn.shutdown();
                                                   });
        });

    hl.run();
}

TEST_CASE("unregister resolve works when errors")
{
    TwoPartyHelper hl(
        [](auto& conn) {
            conn.register_endpoint(seanerbus::msg::Address::locator(), [](auto& conn, auto res) {
                REQUIRE(res.ok());

                auto msg = res.unwrap_ok();

                REQUIRE(msg.payload_type() == UnregisterResolveReqV1::TYPE);

                auto rd = seanerbus::msg::MessageReader<UnregisterResolveReqV1>::from_msg(msg)
                              .unwrap_ok();

                auto addr = seanerbus::msg::Address(0xf00, 0xba5);

                REQUIRE(rd.reader().getAddress().getUpper() == addr.u_.upper);
                REQUIRE(rd.reader().getAddress().getLower() == addr.u_.lower);
                auto bd = seanerbus::msg::MessageBuilder<ErrorResV1>();

                bd.builder().setErrorCode(1);
                bd.builder().setWhat("Test failure!");
                conn.respond_to(msg, bd.to_message(msg.address()),
                                [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
            });
        },
        [](auto& conn) {
            seanerbus::resolve::unregister_resolve(
                conn, seanerbus::msg::Address(0xf00, 0xba5), [](auto& conn, auto res) {
                    REQUIRE(!res.ok());

                    REQUIRE(std::string(res.unwrap_error().what()) == "Test failure!");
                    conn.shutdown();
                });
        });

    hl.run();
}
