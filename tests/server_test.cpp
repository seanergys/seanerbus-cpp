// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
//  SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <seanerbus/backend/seanerbroker/buffer.hpp>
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

class MultiPartyHelper
{

public:
    MultiPartyHelper(std::vector<std::function<void(seanerbus::client::Connection& conn)>> parties)
    : parties_(std::move(parties))
    {
    }

    void run()
    {
        std::vector<std::thread> threads;

        for (const auto& party : parties_)
        {
            threads.emplace_back(runner, party);
            sleep(1);
        }

        for (auto& thread : threads)
        {
            thread.join();
        }
    }

    static void runner(std::function<void(seanerbus::client::Connection& conn)> party)
    {
        seanerbus::client::Connection mock("seanerbroker://localhost:5398",
                                           "seanerbroker://localhost:5398");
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
    std::vector<std::function<void(seanerbus::client::Connection& conn)>> parties_;
};

TEST_CASE("publish_time_value works")
{

    MultiPartyHelper hl(
        { [](auto& conn) {
             conn.subscribe(seanerbus::msg::Entity(100, 10), [](auto& conn, auto err) {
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
              seanerbus::time_series::publish_time_value(conn, seanerbus::msg::Entity(100, 10),
                                                         seanerbus::time::clock::from_time_t(100),
                                                         2, [](auto& conn, auto err) {
                                                             err.unwrap_ok();
                                                             conn.shutdown();
                                                         });
          } });

    hl.run();
}

TEST_CASE("req/res works")
{
    MultiPartyHelper hl(
        { [](auto& conn) {
             conn.register_endpoint(seanerbus::msg::Entity(100, 100), [](auto& conn, auto res) {
                 REQUIRE(res.ok());

                 auto msg = res.unwrap_ok();

                 REQUIRE(msg.payload_type() == HelloWorldReqV1::TYPE);

                 auto rd =
                     seanerbus::msg::MessageReader<HelloWorldReqV1>::from_msg(msg).unwrap_ok();

                 auto bd = seanerbus::msg::MessageBuilder<HelloWorldResV1>();

                 bd.builder().setMsg(std::string("Thank you for your \"") +
                                     rd.reader().getMsg().cStr() + std::string("\""));

                 REQUIRE(std::string(rd.reader().getMsg().cStr()) == "Hello World");

                 conn.respond_to(msg, bd.to_message(msg.entity()),
                                 [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
             });
         },
          [](auto& conn) {
              seanerbus::msg::MessageBuilder<HelloWorldReqV1> bd;

              bd.builder().setMsg("Hello World");

              conn.request(
                  bd.to_message(seanerbus::msg::Entity(100, 100)), [](auto& conn, auto res) {
                      REQUIRE(res.ok());
                      auto msg = std::move(res.unwrap_ok());

                      REQUIRE(msg.payload_type() == HelloWorldResV1::TYPE);

                      auto rd =
                          seanerbus::msg::MessageReader<HelloWorldResV1>::from_msg(msg).unwrap_ok();

                      REQUIRE(std::string(rd.reader().getMsg().cStr()) ==
                              "Thank you for your \"Hello World\"");
                      conn.shutdown();
                  });
          } });

    hl.run();
}

TEST_CASE("req without res fails")
{
    seanerbus::msg::MessageBuilder<HelloWorldReqV1> bd;

    bd.builder().setMsg("Hello World");

    seanerbus::client::Connection conn("seanerbroker://localhost:5398",
                                       "seanerbroker://localhost:5398");

    conn.request(bd.to_message(seanerbus::msg::Entity()), [](auto& conn, auto res) {
        REQUIRE(!res.ok());
        conn.shutdown(seanerbus::Unexpected(res.unwrap_error()));
    });
    seanerbus::client::SimpleEventLoop sl(conn);

    sl.run();
    REQUIRE(!conn.result().ok());
}

TEST_CASE("resolve works")
{
    MultiPartyHelper hl(
        { [](auto& conn) {
             conn.register_endpoint(seanerbus::msg::Entity::locator(), [](auto& conn, auto res) {
                 REQUIRE(res.ok());

                 auto msg = res.unwrap_ok();

                 REQUIRE(msg.payload_type() == ResolveReqV1::TYPE);

                 auto rd = seanerbus::msg::MessageReader<ResolveReqV1>::from_msg(msg).unwrap_ok();

                 REQUIRE(std::string(rd.reader().getName()[0].getKey().cStr()) == "foo");
                 REQUIRE(std::string(rd.reader().getName()[0].getValue().cStr()) == "bar");

                 auto bd = seanerbus::msg::MessageBuilder<ResolveResV1>();

                 seanerbus::msg::Entity entity(0xf00, 0xba5);
                 bd.builder().initEntities(1);
                 bd.builder().getEntities()[0].setUpper(entity.u_.upper);
                 bd.builder().getEntities()[0].setLower(entity.u_.lower);

                 conn.respond_to(msg, bd.to_message(msg.entity()),
                                 [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
             });
         },
          [](auto& conn) {
              std::map<std::string, std::string> name = { { "foo", "bar" } };
              seanerbus::resolve::resolve(conn, name, [](auto& conn, auto res) {
                  REQUIRE(res.ok());
                  auto entitys = res.unwrap_ok().entities();
                  REQUIRE(entitys.size() == 1);
                  REQUIRE(entitys[0] == seanerbus::msg::Entity(0xf00, 0xba5));
                  conn.shutdown();
              });
          } });

    hl.run();
}

TEST_CASE("reverse resolve works")
{
    MultiPartyHelper hl(
        { [](auto& conn) {
             conn.register_endpoint(seanerbus::msg::Entity::locator(), [](auto& conn, auto res) {
                 REQUIRE(res.ok());

                 auto msg = res.unwrap_ok();

                 REQUIRE(msg.payload_type() == ReverseResolveReqV1::TYPE);

                 auto rd =
                     seanerbus::msg::MessageReader<ReverseResolveReqV1>::from_msg(msg).unwrap_ok();

                 auto entity = seanerbus::msg::Entity(0xf00, 0xba5);

                 REQUIRE(rd.reader().getEntity().getUpper() == entity.u_.upper);
                 REQUIRE(rd.reader().getEntity().getLower() == entity.u_.lower);
                 auto bd = seanerbus::msg::MessageBuilder<ReverseResolveResV1>();

                 bd.builder().initName(1);
                 bd.builder().getName()[0].setKey("foo");
                 bd.builder().getName()[0].setValue("bar");

                 conn.respond_to(msg, bd.to_message(msg.entity()),
                                 [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
             });
         },
          [](auto& conn) {
              seanerbus::resolve::reverse_resolve(
                  conn, seanerbus::msg::Entity(0xf00, 0xba5), [](auto& conn, auto res) {
                      REQUIRE(res.ok());
                      auto entitys = res.unwrap_ok();
                      REQUIRE(entitys.size() == 1);
                      std::map<std::string, std::string> name = { { "foo", "bar" } };
                      REQUIRE(entitys == name);
                      conn.shutdown();
                  });
          } });

    hl.run();
}

TEST_CASE("register resolve works")
{
    MultiPartyHelper hl(
        { [](auto& conn) {
             conn.register_endpoint(seanerbus::msg::Entity::locator(), [](auto& conn, auto res) {
                 REQUIRE(res.ok());

                 auto msg = res.unwrap_ok();

                 REQUIRE(msg.payload_type() == RegisterResolveReqV1::TYPE);

                 auto rd =
                     seanerbus::msg::MessageReader<RegisterResolveReqV1>::from_msg(msg).unwrap_ok();

                 auto entity = seanerbus::msg::Entity(0xf00, 0xba5);

                 REQUIRE(rd.reader().getEntity().getUpper() == entity.u_.upper);
                 REQUIRE(rd.reader().getEntity().getLower() == entity.u_.lower);
                 REQUIRE(std::string(rd.reader().getName()[0].getKey().cStr()) == "foo");
                 REQUIRE(std::string(rd.reader().getName()[0].getValue().cStr()) == "bar");
                 auto bd = seanerbus::msg::MessageBuilder<ErrorResV1>();

                 bd.builder().setErrorCode(0);
                 conn.respond_to(msg, bd.to_message(msg.entity()),
                                 [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
             });
         },
          [](auto& conn) {
              seanerbus::resolve::register_resolve(conn, { { "foo", "bar" } },
                                                   seanerbus::msg::Entity(0xf00, 0xba5),
                                                   [](auto& conn, auto res) {
                                                       REQUIRE(res.ok());
                                                       conn.shutdown();
                                                   });
          } });

    hl.run();
}

TEST_CASE("register resolve works when errors")
{
    MultiPartyHelper hl(
        { [](auto& conn) {
             conn.register_endpoint(seanerbus::msg::Entity::locator(), [](auto& conn, auto res) {
                 REQUIRE(res.ok());

                 auto msg = res.unwrap_ok();

                 REQUIRE(msg.payload_type() == RegisterResolveReqV1::TYPE);

                 auto rd =
                     seanerbus::msg::MessageReader<RegisterResolveReqV1>::from_msg(msg).unwrap_ok();

                 auto entity = seanerbus::msg::Entity(0xf00, 0xba5);

                 REQUIRE(rd.reader().getEntity().getUpper() == entity.u_.upper);
                 REQUIRE(rd.reader().getEntity().getLower() == entity.u_.lower);
                 REQUIRE(std::string(rd.reader().getName()[0].getKey().cStr()) == "foo");
                 REQUIRE(std::string(rd.reader().getName()[0].getValue().cStr()) == "bar");
                 auto bd = seanerbus::msg::MessageBuilder<ErrorResV1>();

                 bd.builder().setErrorCode(1);
                 bd.builder().setWhat("Test failure!");
                 conn.respond_to(msg, bd.to_message(msg.entity()),
                                 [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
             });
         },
          [](auto& conn) {
              seanerbus::resolve::register_resolve(
                  conn, { { "foo", "bar" } }, seanerbus::msg::Entity(0xf00, 0xba5),
                  [](auto& conn, auto res) {
                      REQUIRE(!res.ok());

                      REQUIRE(std::string(res.unwrap_error().what()) == "Test failure!");
                      conn.shutdown();
                  });
          } });

    hl.run();
}

TEST_CASE("get_aggregate() works")
{
    MultiPartyHelper hl(
        { [](auto& conn) {
             conn.register_endpoint(seanerbus::msg::Entity::locator(), [](auto& conn, auto res) {
                 REQUIRE(res.ok());

                 auto msg = res.unwrap_ok();

                 REQUIRE(msg.payload_type() == ResolveReqV1::TYPE);

                 auto rd = seanerbus::msg::MessageReader<ResolveReqV1>::from_msg(msg).unwrap_ok();

                 REQUIRE(std::string(rd.reader().getName()[0].getKey().cStr()) == "service");
                 REQUIRE(std::string(rd.reader().getName()[0].getValue().cStr()) ==
                         "time_series_db");

                 auto bd = seanerbus::msg::MessageBuilder<ResolveResV1>();

                 seanerbus::msg::Entity entity(0x0, 0x1);
                 bd.builder().initEntities(1);
                 bd.builder().getEntities()[0].setUpper(entity.u_.upper);
                 bd.builder().getEntities()[0].setLower(entity.u_.lower);

                 conn.respond_to(msg, bd.to_message(msg.entity()),
                                 [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
             });
         },
          [](auto& conn) {
              conn.register_endpoint(seanerbus::msg::Entity(0, 1), [](auto& conn, auto res) {
                  REQUIRE(res.ok());

                  auto msg = res.unwrap_ok();

                  REQUIRE(msg.payload_type() == HistoryReqV1::TYPE);

                  auto rd = seanerbus::msg::MessageReader<HistoryReqV1>::from_msg(msg).unwrap_ok();

                  auto entity = seanerbus::msg::Entity(0x0, 0x1);

                  REQUIRE(rd.reader().getEntity().getUpper() == entity.u_.upper);
                  REQUIRE(rd.reader().getEntity().getLower() == entity.u_.lower);
                  REQUIRE(rd.reader().getStartTime() == 0);
                  REQUIRE(rd.reader().getEndTime() == 100);
                  REQUIRE(rd.reader().getHistoryType() == HistoryType::AGGREGATE);

                  seanerbus::time_series::Aggregate aggr(10.0, 20.0, 30.0, 40UL, 50.0, 60UL);
                  auto bd = seanerbus::msg::MessageBuilder<HistoryResV1>();

                  seanerbus::time_series::History hist({ 0, 1, 2 }, { aggr });
                  hist.to_capnp(bd.builder().initHist());
                  conn.respond_to(msg, bd.to_message(msg.entity()),
                                  [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
              });
          },
          [](auto& conn) {
              seanerbus::time_series::get_aggregate(conn, seanerbus::msg::Entity(0, 1), 0, 100,
                                                    [](auto& conn, auto res) {
                                                        REQUIRE(res.ok());
                                                        auto aggr = res.unwrap_ok();

                                                        conn.shutdown();
                                                    });
          } });

    hl.run();
}

TEST_CASE("get_timeline() works")
{
    MultiPartyHelper hl(
        { [](auto& conn) {
             conn.register_endpoint(seanerbus::msg::Entity::locator(), [](auto& conn, auto res) {
                 REQUIRE(res.ok());

                 auto msg = res.unwrap_ok();

                 REQUIRE(msg.payload_type() == ResolveReqV1::TYPE);

                 auto rd = seanerbus::msg::MessageReader<ResolveReqV1>::from_msg(msg).unwrap_ok();

                 REQUIRE(std::string(rd.reader().getName()[0].getKey().cStr()) == "service");
                 REQUIRE(std::string(rd.reader().getName()[0].getValue().cStr()) ==
                         "time_series_db");

                 auto bd = seanerbus::msg::MessageBuilder<ResolveResV1>();

                 seanerbus::msg::Entity entity(0x0, 0x2);
                 bd.builder().initEntities(1);
                 bd.builder().getEntities()[0].setUpper(entity.u_.upper);
                 bd.builder().getEntities()[0].setLower(entity.u_.lower);

                 conn.respond_to(msg, bd.to_message(msg.entity()),
                                 [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
             });
         },
          [](auto& conn) {
              conn.register_endpoint(seanerbus::msg::Entity(0, 2), [](auto& conn, auto res) {
                  REQUIRE(res.ok());

                  auto msg = res.unwrap_ok();

                  REQUIRE(msg.payload_type() == HistoryReqV1::TYPE);

                  auto rd = seanerbus::msg::MessageReader<HistoryReqV1>::from_msg(msg).unwrap_ok();

                  auto entity = seanerbus::msg::Entity(0x0, 0x1);

                  REQUIRE(rd.reader().getEntity().getUpper() == entity.u_.upper);
                  REQUIRE(rd.reader().getEntity().getLower() == entity.u_.lower);
                  REQUIRE(rd.reader().getStartTime() == 0);
                  REQUIRE(rd.reader().getEndTime() == 100);
                  REQUIRE(rd.reader().getIntervalMax() == 1);
                  REQUIRE(rd.reader().getHistoryType() == HistoryType::FLEX_TIMELINE);
                  auto bd = seanerbus::msg::MessageBuilder<HistoryResV1>();

                  seanerbus::time_series::History hist({ 0, 1, 2 }, { 3, 4, 5 });
                  hist.to_capnp(bd.builder().initHist());
                  conn.respond_to(msg, bd.to_message(msg.entity()),
                                  [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
              });
          },
          [](auto& conn) {
              seanerbus::time_series::get_timeline(
                  conn, seanerbus::msg::Entity(0, 1), 0, 100, 1, [](auto& conn, auto res) {
                      REQUIRE(res.ok());

                      auto hist = res.unwrap_ok();
                      REQUIRE(hist.is_raw());
                      REQUIRE(hist.to_raw_values().ok());

                      std::vector<double> value = { 3, 4, 5 };
                      std::vector<int64_t> time = { 0, 1, 2 };
                      REQUIRE(hist.to_raw_values().unwrap_ok() == value);
                      REQUIRE(hist.get_time_delta() == time);
                      conn.shutdown();
                  });
          } });

    hl.run();
}

TEST_CASE("unregister resolve works when errors")
{
    MultiPartyHelper hl(
        { [](auto& conn) {
             conn.register_endpoint(seanerbus::msg::Entity::locator(), [](auto& conn, auto res) {
                 REQUIRE(res.ok());

                 auto msg = res.unwrap_ok();

                 REQUIRE(msg.payload_type() == UnregisterResolveReqV1::TYPE);

                 auto rd = seanerbus::msg::MessageReader<UnregisterResolveReqV1>::from_msg(msg)
                               .unwrap_ok();

                 auto entity = seanerbus::msg::Entity(0xf00, 0xba5);

                 REQUIRE(rd.reader().getEntity().getUpper() == entity.u_.upper);
                 REQUIRE(rd.reader().getEntity().getLower() == entity.u_.lower);
                 auto bd = seanerbus::msg::MessageBuilder<ErrorResV1>();

                 bd.builder().setErrorCode(1);
                 bd.builder().setWhat("Test failure!");
                 conn.respond_to(msg, bd.to_message(msg.entity()),
                                 [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
             });
         },
          [](auto& conn) {
              seanerbus::resolve::unregister_resolve(
                  conn, seanerbus::msg::Entity(0xf00, 0xba5), [](auto& conn, auto res) {
                      REQUIRE(!res.ok());

                      REQUIRE(std::string(res.unwrap_error().what()) == "Test failure!");
                      conn.shutdown();
                  });
          } });

    hl.run();
}

TEST_CASE("unregister_resolve() works")
{
    MultiPartyHelper hl(
        { [](auto& conn) {
             conn.register_endpoint(seanerbus::msg::Entity::locator(), [](auto& conn, auto res) {
                 REQUIRE(res.ok());

                 auto msg = res.unwrap_ok();

                 REQUIRE(msg.payload_type() == UnregisterResolveReqV1::TYPE);

                 auto rd = seanerbus::msg::MessageReader<UnregisterResolveReqV1>::from_msg(msg)
                               .unwrap_ok();

                 auto entity = seanerbus::msg::Entity(0xf00, 0xba5);

                 REQUIRE(rd.reader().getEntity().getUpper() == entity.u_.upper);
                 REQUIRE(rd.reader().getEntity().getLower() == entity.u_.lower);
                 auto bd = seanerbus::msg::MessageBuilder<ErrorResV1>();

                 bd.builder().setErrorCode(1);
                 bd.builder().setWhat("Test failure!");
                 conn.respond_to(msg, bd.to_message(msg.entity()),
                                 [](auto& conn, auto err) { err.unwrap_ok(), conn.shutdown(); });
             });
         },
          [](auto& conn) {
              seanerbus::resolve::unregister_resolve(
                  conn, seanerbus::msg::Entity(0xf00, 0xba5), [](auto& conn, auto res) {
                      REQUIRE(!res.ok());

                      REQUIRE(std::string(res.unwrap_error().what()) == "Test failure!");
                      conn.shutdown();
                  });
          } });
}
