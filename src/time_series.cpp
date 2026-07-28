// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/helpers/time_series.hpp>

#include <seanerbus/msg/helpers.hpp>

#include <stdexcept>

#include <capnp/message.h>
#include <capnp/serialize.h>
#include <seanerbus/msg/msg.capnp.h>

namespace seanerbus::helpers
{

namespace
{
void get_timeline_res(seanerbus::client::Connection& conn, const seanerbus::Message& msg,
                      const std::function<void(client::Connection&, History)>& on_timeline)
{
    if (!msg::is_payload_type<HistoryResV1>(msg.payload.first))
    {
        throw std::runtime_error(
            fmt::format("Expected HistoryResV1 as response to HistoryReqV1, got {} instead",
                        msg::payload_type_to_str(msg.payload.first)));
    }

    capnp::MallocMessageBuilder msg_builder;

    msg::initMessageBuilderFromVec(msg_builder, msg.payload.second);

    ::HistoryResV1::Reader rd = msg_builder.getRoot<::HistoryResV1>();

    if (rd.getOkOrErr().which() == ::HistoryResV1::OkOrErr::ERR)
    {
        throw std::runtime_error(
            fmt::format("Requesting Timeline data from Time-Series Database failed: {}",
                        rd.getOkOrErr().getErr().cStr()));
    }

    on_timeline(conn, History(rd.getOkOrErr().getOk()));
}
} // namespace

void get_timeline(client::Connection& conn, const Address& addr, uint64_t start, uint64_t end,
                  uint64_t interval_max,
                  const std::function<void(client::Connection&, History)>& on_timeline)
{
    resolve(conn, { { "service", "time_series_db" } },
            [addr, start, end, interval_max, &on_timeline](auto& conn, auto addrs) {
                if (addrs.size() != 1)
                {
                    throw std::runtime_error(
                        "Could not resolve address of time-series DB service, is it running?");
                }

                capnp::MallocMessageBuilder msg_builder;

                ::HistoryReqV1::Builder bd = msg_builder.initRoot<::HistoryReqV1>();

                bd.setHistoryType(::HistoryType::FLEX_TIMELINE);
                bd.setStartTime(start);
                bd.setEndTime(end);
                auto addr_bd = bd.initAddress();
                addr_bd.setLower(addr.u_.lower);
                addr_bd.setUpper(addr.u_.upper);
                bd.setIntervalMax(interval_max);

                auto res = capnp::messageToFlatArray(msg_builder);
                conn.request(
                    addrs[0], msg::to_payload_pair(::HistoryReqV1::TYPE, res),
                    [on_timeline](seanerbus::client::Connection& conn, const Message& msg) {
                        get_timeline_res(conn, msg, on_timeline);
                    });
            });
}

namespace
{
void get_aggregate_res(seanerbus::client::Connection& conn, const seanerbus::Message& msg,
                       const std::function<void(client::Connection& conn, Aggregate)>& on_aggregate)
{

    if (msg::is_payload_type<HistoryResV1>(msg.payload.first))
    {
        throw std::runtime_error(
            fmt::format("Expected HistoryResV1 as response to HistoryReqV1, got {} instead",
                        msg::payload_type_to_str(msg.payload.first)));
    }

    capnp::MallocMessageBuilder msg_builder;

    msg::initMessageBuilderFromVec(msg_builder, msg.payload.second);

    ::HistoryResV1::Reader rd = msg_builder.getRoot<::HistoryResV1>();

    if (rd.getOkOrErr().which() == ::HistoryResV1::OkOrErr::ERR)
    {
        throw std::runtime_error(
            fmt::format("Requesting Timeline data from Time-Series Database failed: {}",
                        rd.getOkOrErr().getErr().cStr()));
    }

    auto hist = History(rd.getOkOrErr().getOk());

    if (hist.is_raw())
    {
        throw std::runtime_error(
            "Requested an aggregate, got raw values from Time-Series DB instead!");
    }

    on_aggregate(conn, hist.get_aggr()[0]);
}
} // namespace

void get_aggregate(client::Connection& conn, const Address& addr, uint64_t start, uint64_t end,
                   const std::function<void(client::Connection& conn, Aggregate)>& on_aggregate)
{
    resolve(conn, { { "service", "time_series_db" } },
            [addr, start, end, on_aggregate](auto& conn, auto addrs) {
                if (addrs.size() != 1)
                {
                    throw std::runtime_error(
                        "Could not resolve address of time-series DB service, is it running?");
                }

                capnp::MallocMessageBuilder msg_builder;

                ::HistoryReqV1::Builder bd = msg_builder.initRoot<::HistoryReqV1>();

                bd.setHistoryType(::HistoryType::AGGREGATE);
                bd.setStartTime(start);
                bd.setEndTime(end);
                auto addr_bd = bd.initAddress();
                addr_bd.setLower(addr.u_.lower);
                addr_bd.setUpper(addr.u_.upper);
                bd.setIntervalMax(0);

                auto res = capnp::messageToFlatArray(msg_builder);
                conn.request(
                    addrs[0], msg::to_payload_pair(::HistoryReqV1::TYPE, res),
                    [&on_aggregate](seanerbus::client::Connection& conn, const Message& msg) {
                        get_aggregate_res(conn, msg, on_aggregate);
                    });
            });
}

void publish_time_value(
    client::Connection& conn, const Address& addr, uint64_t time, double value,
    const std::function<void(client::Connection& conn, client::ConnectionError)>& on_publish)
{

    capnp::MallocMessageBuilder msg_builder;

    ::TimeValueV1::Builder tv_msg = msg_builder.initRoot<::TimeValueV1>();

    tv_msg.setTime(time);
    tv_msg.setValue(value);
    auto res = capnp::messageToFlatArray(msg_builder);

    auto payload = msg::to_payload_pair(::TimeValueV1::TYPE, res);

    conn.publish(addr, payload, on_publish);
}
} // namespace seanerbus::helpers
