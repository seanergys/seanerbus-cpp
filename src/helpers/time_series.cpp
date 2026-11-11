// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/helpers/time_series.hpp>

#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>
#include <seanerbus/time/time.hpp>

#include <vector>

#include <capnp/message.h>
#include <capnp/serialize.h>
#include <seanerbus/msg/msg.capnp.h>

namespace seanerbus::time_series
{

namespace
{
void get_timeline_res(seanerbus::client::Connection& conn, Expected<msg::Message, Error> res,
                      const std::function<void(client::Connection&,
                                               Expected<time_series::History, Error>)>& on_timeline)
{
    if (!res.ok())
    {
        on_timeline(conn, Unexpected(res.unwrap_error()));
        return;
    }
    const auto& msg = res.unwrap_ok();

    if (msg.payload_type() == MessageTypes::HISTORY_RES_V1)
    {
        auto msg_reader_res = msg::MessageReader<HistoryResV1>::from_msg(msg);
        if (!msg_reader_res.ok())

        {
            on_timeline(conn, Unexpected(res.unwrap_error()));
            return;
        }
        auto msg_reader = msg_reader_res.unwrap_ok();

        on_timeline(conn, Expected<time_series::History, Error>(
                              time_series::History(msg_reader.reader().getHist())));
        return;
    }
    if (msg.payload_type() == MessageTypes::ERROR_RES_V1)
    {
        auto msg_reader_res = msg::MessageReader<ErrorResV1>::from_msg(msg);
        if (!msg_reader_res.ok())

        {
            on_timeline(conn, Unexpected(res.unwrap_error()));
            return;
        }
        auto msg_reader = msg_reader_res.unwrap_ok();
        on_timeline(conn, Unexpected(Error(fmt::format(
                              "Requesting Timeline data from Time-Series Database failed: {}",
                              msg_reader.reader().getWhat().cStr()))));
        return;
    }
    on_timeline(conn, Unexpected(Error(fmt::format("Got Unknown response message: {}",
                                                   msg.payload_type_to_str()))));
}
} // namespace

void get_timeline(client::Connection& conn, const msg::Entity& entity, uint64_t start, uint64_t end,
                  uint64_t interval_max,
                  std::function<void(client::Connection&, Expected<History, Error>)>
                      on_timeline) // NOLINT(performance-unnecessary-value-param)
{
    // First step: resolve entity of database daemon
    resolve::resolve(
        conn,
        seanerbus::Query(std::map<std::string, std::string>{ { "service", "time_series_db" } }),
        [entity, start, end, interval_max,
         on_timeline](client::Connection& conn, Expected<resolve::ResolveResult, Error> res) {
            if (!res.ok())
            {
                on_timeline(conn, Unexpected(res.unwrap_error()));
                return;
            }

            auto entitys = res.unwrap_ok().entities();
            if (entitys.size() != 1)
            {
                on_timeline(
                    conn,
                    Unexpected(Error(
                        "Could not resolve entity of time-series DB service, is it running?")));
                return;
            }

            auto db_entity = entitys[0];

            msg::MessageBuilder<HistoryReqV1> msg_builder;
            msg_builder.builder().setHistoryType(::HistoryType::FLEX_TIMELINE);
            msg_builder.builder().setStartTime(start);
            msg_builder.builder().setEndTime(end);
            msg_builder.builder().setIntervalMax(interval_max);

            auto entity_builder = msg_builder.builder().initEntity();
            entity.to_capnp(entity_builder);

            conn.request(msg_builder.to_message(db_entity),
                         [on_timeline](seanerbus::client::Connection& conn,
                                       Expected<msg::Message, Error> msg) {
                             get_timeline_res(conn, std::move(msg), on_timeline);
                         });
        });
}

namespace
{
void get_aggregate_res(
    seanerbus::client::Connection& conn, Expected<msg::Message, Error> res,
    const std::function<void(client::Connection& conn, Expected<Aggregate, Error>)>& on_aggregate)
{

    if (!res.ok())
    {
        on_aggregate(conn, Unexpected(res.unwrap_error()));
        return;
    }
    const auto& msg = res.unwrap_ok();

    if (msg.payload_type() == MessageTypes::HISTORY_RES_V1)
    {
        auto msg_reader_res = msg::MessageReader<HistoryResV1>::from_msg(msg);
        if (!msg_reader_res.ok())

        {
            on_aggregate(conn, Unexpected(res.unwrap_error()));
            return;
        }
        auto msg_reader = msg_reader_res.unwrap_ok();
        auto hist = History(msg_reader.reader().getHist());
        if (hist.is_raw())
        {
            on_aggregate(
                conn, Unexpected(Error(
                          "Requested an aggregate, got raw values from Time-Series DB instead!")));
        }

        auto aggr = hist.to_aggr_values().unwrap_ok()[0];

        on_aggregate(conn, Expected<Aggregate, Error>(
                               std::move(aggr))); // NOLINT(performance-move-const-arg)
        return;
    }

    if (msg.payload_type() == MessageTypes::ERROR_RES_V1)
    {
        auto msg_reader_res = msg::MessageReader<ErrorResV1>::from_msg(msg);
        if (!msg_reader_res.ok())

        {
            on_aggregate(conn, Unexpected(res.unwrap_error()));
        }
        auto msg_reader = msg_reader_res.unwrap_ok();
        on_aggregate(conn, Unexpected(Error(fmt::format(
                               "Requesting Timeline data from Time-Series Database failed: {}",
                               msg_reader.reader().getWhat().cStr()))));
        return;
    }
    on_aggregate(conn, Unexpected(Error(fmt::format("Got Unknown response message: {}",
                                                    msg.payload_type_to_str()))));
}
} // namespace

void get_aggregate(
    client::Connection& conn, const msg::Entity& entity, uint64_t start, uint64_t end,
    std::function<void(client::Connection& conn, Expected<Aggregate, Error>)> on_aggregate)
{
    resolve::resolve(
        conn,
        seanerbus::Query(std::map<std::string, std::string>{ { "service", "time_series_db" } }),
        [entity, start, end, on_aggregate](client::Connection& conn,
                                           Expected<resolve::ResolveResult, Error> res) {
            if (!res.ok())
            {
                on_aggregate(conn, Unexpected(res.unwrap_error()));
                return;
            }
            auto entitys = res.unwrap_ok().entities();
            if (entitys.size() != 1)
            {
                on_aggregate(
                    conn,
                    Unexpected(Error(
                        "Could not resolve entity of time-series DB service, is it running?")));
                return;
            }

            auto db_entity = entitys[0];

            msg::MessageBuilder<HistoryReqV1> msg_builder;

            msg_builder.builder().setHistoryType(::HistoryType::AGGREGATE);
            msg_builder.builder().setStartTime(start);
            msg_builder.builder().setEndTime(end);
            msg_builder.builder().setIntervalMax(0);

            auto entity_bd = msg_builder.builder().initEntity();
            entity.to_capnp(entity_bd);

            conn.request(msg_builder.to_message(db_entity), [on_aggregate](auto& conn, auto msg) {
                get_aggregate_res(conn, std::move(msg), on_aggregate);
            });
        });
}

void publish_time_value(client::Connection& conn, const msg::Entity& entity,
                        seanerbus::time::clock::time_point tp, double value,
                        std::function<void(client::Connection&, Expected<void, Error>)>
                            on_publish) // NOLINT(performance-unnecessary-value-param)
{
    msg::MessageBuilder<TimeValueV1> msg_builder;

    msg_builder.builder().setTime(tp.time_since_epoch().count());
    msg_builder.builder().setValue(value);

    conn.publish(msg_builder.to_message(entity), on_publish);
}
} // namespace seanerbus::time_series
