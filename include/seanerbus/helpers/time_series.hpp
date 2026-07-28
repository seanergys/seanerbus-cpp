// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/client/connection.hpp>
#include <seanerbus/client/simple_event_loop.hpp>
#include <seanerbus/helpers/resolve.hpp>
#include <seanerbus/internal/message.hpp>

#include <variant>

#include <cstdint>

#include <seanerbus/msg/msg.capnp.h>

namespace seanerbus::helpers
{
/**
 * The SeanerBUS Time-Series DB support automatic pre-aggregation.
 *
 * This type encodes those Aggregates.
 */
struct Aggregate
{
public:
    Aggregate(const ::Aggregate::Reader& rd)
    : minimum(rd.getMinimum()), maximum(rd.getMaximum()), sum(rd.getSum()), count(rd.getCount()),
      integral(rd.getIntegral()), activeTime(rd.getActiveTime())
    {
    }

    Aggregate() = default;

    void to_capnp(::Aggregate::Builder bld) const
    {
        bld.setMinimum(minimum);
        bld.setMaximum(maximum);
        bld.setSum(sum);
        bld.setCount(count);
        bld.setIntegral(integral);
        bld.setActiveTime(activeTime);
    }

    /**
     * The minimum value in the interval
     */
    double minimum;
    /**
     * The maximum value in the interval
     */
    double maximum;
    /**
     * The sum of the values in the interval
     */
    double sum;
    /**
     * The number of raw metric events that fall into the interval.
     *
     * The mean over the Aggregate is thus:
     *
     *      aggr.sum/aggr.count
     */
    uint64_t count;
    /**
     * The integral of the metric over the interval.
     *
     * TODO: Explain difference to sum
     */
    double integral;
    /**
     * TODO: Explain
     */
    uint64_t activeTime;
};

class History
{
public:
    History() : time_delta({}), values(std::vector<double>{})
    {
    }

    History(std::vector<int64_t> time_delta, std::vector<double> values)
    : time_delta(std::move(time_delta)), values(std::move(values))
    {
    }

    History(std::vector<int64_t> time_delta, std::vector<Aggregate> aggrs)
    : time_delta(std::move(time_delta)), values(std::move(aggrs))
    {
    }

    History(::History::Reader rd)
    {
        time_delta.reserve(rd.getTimeDelta().size());

        for (const auto& td : rd.getTimeDelta())
        {
            time_delta.emplace_back(td);
        }

        auto values_rd = rd.getRawOrAgg();
        switch (values_rd.which())
        {
        case ::History::RawOrAgg::AGGREGATE:
        {
            values = std::vector<Aggregate>();

            auto& aggr_values = std::get<std::vector<Aggregate>>(values);

            for (const auto& aggr : values_rd.getAggregate())
            {
                aggr_values.emplace_back(aggr);
            }
            break;
        }
        case ::History::RawOrAgg::VALUE:
        {
            values = std::vector<double>();
            auto& double_values = std::get<std::vector<double>>(values);
            for (const auto& value : values_rd.getValue())
            {
                double_values.emplace_back(value);
            }
        }
        break;
        }
    }

    void to_capnp(::History::Builder bld)
    {
        auto tds = bld.initTimeDelta(time_delta.size());

        for (size_t i = 0; i < time_delta.size(); i++)
        {
            tds.set(i, time_delta[i]);
        }

        if (std::holds_alternative<std::vector<double>>(values))
        {
            auto& raw_values = std::get<std::vector<double>>(values);

            auto raw_values_bld = bld.getRawOrAgg().initValue(raw_values.size());
            for (size_t i = 0; i < raw_values.size(); i++)
            {
                raw_values_bld.set(i, raw_values[i]);
            }
        }
        else
        {
            auto& aggr_values = std::get<std::vector<Aggregate>>(values);

            auto aggr_values_bld = bld.getRawOrAgg().initAggregate(aggr_values.size());

            for (size_t i = 0; i < aggr_values.size(); i++)
            {
                aggr_values[i].to_capnp(aggr_values_bld[i]);
            }
        }
    }

    /**
     * Checks if the queried data is made of raw values, e.g. pure pairs of integer timestamp
     * and double value
     */
    bool is_raw()
    {
        return std::holds_alternative<std::vector<double>>(values);
    }

    /**
     * Retrieves the values from the query, if the History contains raw metric values.
     *
     * (e.g. is_raw() MUST be true for this function to return values)
     *
     * @returns A vector of the values in the query.
     */
    std::vector<double> get_raw()
    {
        if (std::holds_alternative<std::vector<double>>(values))
        {
            return std::get<std::vector<double>>(values);
        }

        throw std::runtime_error("Tried to get raw values from an aggregated history!");
    }

    /**
     * Retrieves the values from the query, if the History contains pre-aggregated Aggregates.
     *
     * (e.g. is_raw() MUST be false for this function to return values)
     *
     * @returns A vector of the Aggregate in the query
     */
    std::vector<Aggregate> get_aggr()
    {
        if (std::holds_alternative<std::vector<Aggregate>>(values))
        {
            return std::get<std::vector<Aggregate>>(values);
        }
        throw std::runtime_error("Tried to get aggregated values from a raw history!");
    }

    /**
     * Retrieves the timestamps from the query.
     *
     *      hist.get_time_delta().size() == hist.get_raw().size()
     *
     * Is required to hold.
     *
     * @returns A vector of timestamps
     */
    std::vector<int64_t> get_time_delta()
    {
        return time_delta;
    }

private:
    std::vector<int64_t> time_delta;
    std::variant<std::vector<double>, std::vector<Aggregate>> values;
};
/**
 * For the metric associated with addr, query data from timepoints start to end.
 *
 * @param addr The address of the metric we want to query.
 * @param start The timepoint from which the query starts
 * @param end  The timepoint at which the query stops
 * @param interval_max TODO: Describe, leave as 0 for now
 * @param on_timeline void(Connection&, History) callback to call with the result of the timeline
 * request.
 *
 */
void get_timeline(client::Connection& conn, const Address& addr, uint64_t start, uint64_t end,
                  uint64_t interval_max,
                  const std::function<void(client::Connection&, History)>& on_timeline);

/**
 * Get ONE aggregate of information about the a metric in the time frame start to end.
 *
 * The msg::Aggregate will contain certain statistical measures of the metric in the time-frame
 * [start,end] e.g. minimum, maximum, how many values fall into the time-frame etc.
 *
 * @param addr The address of the metric to query
 * @param start startpoint of Aggregate
 * @param end endpoint of Aggregate
 * @param on_aggregate void(Connection&, Aggregate) callback to call with the result of the
 * aggregate request.
 *
 */
void get_aggregate(client::Connection& conn, const Address& addr, uint64_t start, uint64_t end,
                   const std::function<void(client::Connection& conn, Aggregate)>& on_aggregate);

void publish_time_value(
    client::Connection& conn, const Address& addr, uint64_t time, double value,
    const std::function<void(client::Connection& conn, client::ConnectionError)>& on_publish);
} // namespace seanerbus::helpers
