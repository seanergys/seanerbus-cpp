// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/helpers/time_series.hpp>

#include <stdexcept>

#include "seanerbus/msg/helpers.hpp"
#include "seanerbus/msg/history_res_v1.hpp"
#include "seanerbus/msg/msg.capnp.h"

namespace seanerbus::helpers
{

namespace
{
void get_timeline_res(seanerbus::client::Connection& conn, const seanerbus::Message& msg,
                      const std::function<void(client::Connection&, msg::History)>& on_timeline)
{
    if (msg.payload.first != (uint64_t)MessageTypes::HISTORY_RES_V1)
    {
        throw std::runtime_error(
            fmt::format("Expected HistoryResV1 as response to HistoryReqV1, got {} instead",
                        msg::payload_type_to_str(msg.payload.first)));
    }

    auto res = msg::HistoryResV1(msg.payload);

    if (!res.success())
    {
        throw std::runtime_error(fmt::format(
            "Requesting Timeline data from Time-Series Database failed: {}", res.get_error()));
    }

    on_timeline(conn, res.get_history());
}
} // namespace

void get_timeline(client::Connection& conn, const Address& addr, uint64_t start, uint64_t end,
                  uint64_t interval_max,
                  const std::function<void(client::Connection&, msg::History)>& on_timeline)
{
    resolve(conn, { { "service", "time_series_db" } },
            [addr, start, end, interval_max, &on_timeline](auto& conn, auto addrs) {
                if (addrs.size() != 1)
                {
                    throw std::runtime_error(
                        "Could not resolve address of time-series DB service, is it running?");
                }

                conn.request(
                    addrs[0],
                    msg::HistoryReqV1(addr, start, end, interval_max,
                                      msg::HistoryType::FLEX_TIMELINE)
                        .to_capnp(),
                    [on_timeline](seanerbus::client::Connection& conn, const Message& msg) {
                        get_timeline_res(conn, msg, on_timeline);
                    });
            });
}

namespace
{
void get_aggregate_res(
    seanerbus::client::Connection& conn, const seanerbus::Message& msg,
    const std::function<void(client::Connection& conn, msg::Aggregate)>& on_aggregate)
{
    if (msg.payload.first != (uint64_t)MessageTypes::HISTORY_RES_V1)
    {
        throw std::runtime_error(
            fmt::format("Expected HistoryResV1 as response to HistoryReqV1, got {} instead",
                        msg::payload_type_to_str(msg.payload.first)));
    }

    auto res = msg::HistoryResV1(msg.payload);

    if (!res.success())
    {
        throw std::runtime_error(fmt::format(
            "Requesting Timeline data from Time-Series Database failed: {}", res.get_error()));
    }

    if (res.get_history().is_raw())
    {
        throw std::runtime_error(
            "Requested an aggregate, got raw values from Time-Series DB instead!");
    }

    on_aggregate(conn, res.get_history().get_aggr()[0]);
}
} // namespace

void get_aggregate(
    client::Connection& conn, const Address& addr, uint64_t start, uint64_t end,
    const std::function<void(client::Connection& conn, msg::Aggregate)>& on_aggregate)
{
    resolve(conn, { { "service", "time_series_db" } },
            [addr, start, end, on_aggregate](auto& conn, auto addrs) {
                if (addrs.size() != 1)
                {
                    throw std::runtime_error(
                        "Could not resolve address of time-series DB service, is it running?");
                }

                conn.request(
                    addrs[0],
                    msg::HistoryReqV1(addr, start, end, 0, msg::HistoryType::AGGREGATE).to_capnp(),
                    [&on_aggregate](seanerbus::client::Connection& conn, const Message& msg) {
                        get_aggregate_res(conn, msg, on_aggregate);
                    });
            });
}
} // namespace seanerbus::helpers
