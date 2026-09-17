// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/helpers/resolve.hpp>
#include <seanerbus/time/time.hpp>

#include <variant>

#include <cstdint>

#include <seanerbus/msg/msg.capnp.h>

namespace seanerbus::time_series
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

    Aggregate(double minimum, double maximum, double sum, uint64_t count, double integral,
              uint64_t active_time)
    : minimum(minimum), maximum(maximum), sum(sum), count(count), integral(integral),
      activeTime(active_time)
    {
    }

    Aggregate() = default;

    ~Aggregate() = default;
    Aggregate(Aggregate&&) = default;
    Aggregate(const Aggregate&) = default;

    Aggregate& operator=(const Aggregate&) = default;
    Aggregate& operator=(Aggregate&&) = default;

    /**
     * Puts the content of this Aggregate into the SeanerBUS Message Standard Aggregate Builder
     * given by bld
     *
     * @param bld The Aggregate Message to put this Aggregate into
     */
    void to_capnp(::Aggregate::Builder bld) const
    {
        bld.setMinimum(minimum);
        bld.setMaximum(maximum);
        bld.setSum(sum);
        bld.setCount(count);
        bld.setIntegral(integral);
        bld.setActiveTime(activeTime);
    }

    friend bool operator==(const Aggregate& lhs, const Aggregate& rhs)
    {
        return lhs.minimum == rhs.minimum && lhs.maximum == rhs.maximum && lhs.sum == rhs.sum &&
               lhs.count == rhs.count && lhs.integral == rhs.integral &&
               lhs.activeTime == rhs.activeTime;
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

/**
 * Encodes a response from the time-series database.
 *
 * This can either contain:
 *    1. timestamps and pre-aggregated values
 *    2. timestamps and raw values.
 */
class History
{
public:
    History() : time_delta({}), values(std::vector<double>{})
    {
    }

    History(History&& other) noexcept
    : time_delta(std::move(other.time_delta)), values(std::move(other.values))
    {
    }

    History& operator=(History&& other) noexcept
    {
        this->time_delta = other.time_delta;
        this->values = other.values;

        return *this;
    }

    History(const History&) = delete;

    History& operator=(const History&) = delete;

    ~History() = default;
    /**
     * Creates a History from raw time-series values
     */
    History(std::vector<int64_t> time_delta, std::vector<double> values)
    : time_delta(std::move(time_delta)), values(std::move(values))
    {
    }

    /**
     * Creates a History from pre-aggregated time-series values
     */
    History(std::vector<int64_t> time_delta, std::vector<Aggregate> aggrs)
    : time_delta(std::move(time_delta)), values(std::move(aggrs))
    {
    }

    /**
     * Constructs a History object from the SeanerBUS Message Standard message referenced by Reader
     */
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

            values = aggr_values;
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

            values = double_values;
        }
        break;
        }
    }

    friend bool operator==(const History& lhs, const History& rhs)
    {
        return lhs.time_delta == rhs.time_delta && lhs.values == rhs.values;
    }

    /**
     * Writes the content of  the History into the SeanerBUS Message Standard type referenced by
     * builder.
     */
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
    Expected<std::vector<double>, Error> to_raw_values()
    {
        if (std::holds_alternative<std::vector<double>>(values))
        {
            auto val = values;
            return std::move(std::get<std::vector<double>>(val));
        }

        return Unexpected(Error("Tried to get raw values from an aggregated history!"));
    }

    /**
     * Retrieves the values from the query, if the History contains pre-aggregated Aggregates.
     *
     * (e.g. is_raw() MUST be false for this function to return values)
     *
     * @returns A vector of the Aggregate in the query
     */
    Expected<std::vector<Aggregate>, Error> to_aggr_values()
    {
        if (std::holds_alternative<std::vector<Aggregate>>(values))
        {
            auto val = values;
            return std::move(std::get<std::vector<Aggregate>>(val));
        }
        return Unexpected(Error("Tried to get raw values from an aggregated history!"));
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
 * For the metric associated with entity, query data from timepoints start to end.
 *
 * @param entity The entity of the metric we want to query.
 * @param start The timepoint from which the query starts
 * @param end  The timepoint at which the query stops
 * @param interval_max TODO: Describe, leave as 0 for now
 * @param on_timeline callback to call with the result of the timeline request.
 *
 */
void get_timeline(client::Connection& conn, const msg::Entity& entity, uint64_t start, uint64_t end,
                  uint64_t interval_max,
                  std::function<void(client::Connection&, Expected<History, Error>)> on_timeline);

/**
 * Get ONE aggregate of information about the a metric in the time frame start to end.
 *
 * The msg::Aggregate will contain certain statistical measures of the metric in the time-frame
 * [start,end] e.g. minimum, maximum, how many values fall into the time-frame etc.
 *
 * @param entity The entity of the metric to query
 * @param start startpoint of Aggregate
 * @param end endpoint of Aggregate
 * @param on_aggregate callback to call with the result of the aggregate request.
 *
 */
void get_aggregate(
    client::Connection& conn, const msg::Entity& entity, uint64_t start, uint64_t end,
    std::function<void(client::Connection& conn, Expected<Aggregate, Error>)> on_aggregate);

/**
 * Publishes a single time value pair.
 *
 * @param conn The connection to use for publishing
 * @param entity The entity to publish to
 * @param time The timestamp of the Time-Value to publish
 * @param value The value of the Time-Value to publish.
 * @param on_publish Callback to be called when the TimeValue pair has been published or an error
 * has been encountered.
 */
void publish_time_value(
    client::Connection& conn, const msg::Entity& entity, seanerbus::time::clock::time_point tp,
    double value, std::function<void(client::Connection& conn, Expected<void, Error>)> on_publish);
} // namespace seanerbus::helpers
