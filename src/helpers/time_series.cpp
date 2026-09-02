// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/helpers/time_series.hpp>

#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <exception>
#include <vector>

#include <capnp/message.h>
#include <capnp/serialize.h>
#include <seanerbus/msg/msg.capnp.h>

namespace seanerbus::time_series
{

namespace
{
void get_timeline_res(seanerbus::client::req_res::Connection& conn,
                      Expected<msg::Message, Error> msg,
                      const std::function<void(client::req_res::Connection&,
                                               Expected<time_series::History, Error>)>& on_timeline)
{
    if (!msg.ok())
    {
        on_timeline(conn, Expected<History, Error>(msg.unwrap_error()));
    }

    try
    {
        auto msg_reader_res = msg::MessageReader<HistoryResV1>::from_msg(msg.unwrap_ok());

        if (!msg_reader_res.ok())
        {
            on_timeline(conn, Expected<History, Error>(msg_reader_res.unwrap_error()));
        }

        auto msg_reader = msg_reader_res.unwrap_ok();
        if (msg_reader.reader().getOkOrErr().which() == ::HistoryResV1::OkOrErr::ERR)
        {
            on_timeline(conn, Unexpected<Error>(fmt::format(
                                  "Requesting Timeline data from Time-Series Database failed: {}",
                                  msg_reader.reader().getOkOrErr().getErr().cStr())));
        }

        on_timeline(conn, Expected<time_series::History, Error>(
                              time_series::History(msg_reader.reader().getOkOrErr().getOk())));
    }
    catch (std::exception& e)
    {
        on_timeline(conn, Unexpected<Error>(fmt::format("Could not get timeline: {}", e.what())));
    }
}
} // namespace

void get_timeline(
    client::req_res::Connection& conn, const msg::Address& addr, uint64_t start, uint64_t end,
    uint64_t interval_max,
    const std::function<void(client::req_res::Connection&, Expected<History, Error>)>& on_timeline)
{
    // First step: resolve address of database daemon
    resolve::resolve(
        conn, { { "service", "time_series_db" } },
        [addr, start, end, interval_max, &on_timeline](
            client::req_res::Connection& conn, Expected<std::vector<msg::Address>, Error> res) {
            if (!res.ok())
            {
                on_timeline(conn, Unexpected(res.unwrap_error()));
            }

            auto addrs = res.unwrap_ok();
            if (addrs.size() != 1)
            {
                on_timeline(
                    conn,
                    Unexpected(Error(
                        "Could not resolve address of time-series DB service, is it running?")));
            }

            auto db_addr = addrs[0];

            msg::MessageBuilder<HistoryReqV1> msg_builder;
            msg_builder.builder().setHistoryType(::HistoryType::FLEX_TIMELINE);
            msg_builder.builder().setStartTime(start);
            msg_builder.builder().setEndTime(end);
            msg_builder.builder().setIntervalMax(interval_max);

            auto addr_builder = msg_builder.builder().initAddress();
            addr.to_capnp(addr_builder);

            conn.request(msg_builder.to_message(db_addr),
                         [on_timeline](seanerbus::client::req_res::Connection& conn,
                                       Expected<msg::Message, Error> msg) {
                             get_timeline_res(conn, std::move(msg), on_timeline);
                         });
        });
}

namespace
{
void get_aggregate_res(seanerbus::client::req_res::Connection& conn,
                       Expected<msg::Message, Error> res,
                       const std::function<void(client::req_res::Connection& conn,
                                                Expected<Aggregate, Error>)>& on_aggregate)
{

    if (!res.ok())
    {
        on_aggregate(conn, Unexpected(res.unwrap_error()));
    }
    const auto& msg = res.unwrap_ok();

    auto msg_reader_res = msg::MessageReader<HistoryResV1>::from_msg(msg);
    if (!msg_reader_res.ok())

    {
        on_aggregate(conn, Unexpected(res.unwrap_error()));
    }

    auto msg_reader = msg_reader_res.unwrap_ok();
    if (msg_reader.reader().getOkOrErr().which() == ::HistoryResV1::OkOrErr::ERR)
    {
        on_aggregate(conn, Unexpected(Error(fmt::format(
                               "Requesting Timeline data from Time-Series Database failed: {}",
                               msg_reader.reader().getOkOrErr().getErr().cStr()))));
    }

    auto hist = History(msg_reader.reader().getOkOrErr().getOk());
    if (hist.is_raw())
    {
        on_aggregate(conn,
                     Unexpected(Error(
                         "Requested an aggregate, got raw values from Time-Series DB instead!")));
    }

    auto aggr = hist.to_aggr_values().unwrap_ok()[0];

    on_aggregate(conn,
                 Expected<Aggregate, Error>(std::move(aggr))); // NOLINT(performance-move-const-arg)
}
} // namespace

void get_aggregate(client::req_res::Connection& conn, const msg::Address& addr, uint64_t start,
                   uint64_t end,
                   const std::function<void(client::req_res::Connection& conn,
                                            Expected<Aggregate, Error>)>& on_aggregate)
{
    resolve::resolve(
        conn, { { "service", "time_series_db" } },
        [addr, start, end, on_aggregate](client::req_res::Connection& conn,
                                         Expected<std::vector<msg::Address>, Error> res) {
            if (!res.ok())
            {
                on_aggregate(conn, Unexpected(res.unwrap_error()));
            }
            auto addrs = res.unwrap_ok();
            if (addrs.size() != 1)
            {
                on_aggregate(
                    conn,
                    Unexpected(Error(
                        "Could not resolve address of time-series DB service, is it running?")));
            }

            auto db_addr = addrs[0];

            msg::MessageBuilder<HistoryReqV1> msg_builder;

            msg_builder.builder().setHistoryType(::HistoryType::AGGREGATE);
            msg_builder.builder().setStartTime(start);
            msg_builder.builder().setEndTime(end);
            msg_builder.builder().setIntervalMax(0);

            auto addr_bd = msg_builder.builder().initAddress();
            addr.to_capnp(addr_bd);

            conn.request(msg_builder.to_message(db_addr), [&on_aggregate](auto& conn, auto msg) {
                get_aggregate_res(conn, std::move(msg), on_aggregate);
            });
        });
}

void publish_time_value(
    client::pub_sub::Connection& conn, const msg::Address& addr, uint64_t time, double value,
    const std::function<void(client::pub_sub::Connection&, Expected<void, Error>)>& on_publish)
{
    msg::MessageBuilder<TimeValueV1> msg_builder;

    msg_builder.builder().setTime(time);
    msg_builder.builder().setValue(value);

    conn.publish(msg_builder.to_message(addr), on_publish);
}
} // namespace seanerbus::time_series
