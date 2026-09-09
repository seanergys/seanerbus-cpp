// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once
#include <chrono>

#include <ctime>

namespace seanerbus::time
{

class clock
{
public:
    typedef std::chrono::nanoseconds duration;
    typedef duration::rep rep;
    typedef duration::period period;
    typedef std::chrono::time_point<seanerbus::time::clock> time_point;

    static time_point now() noexcept
    {
        struct timespec t;
        clock_gettime(CLOCK_REALTIME, &t);
        return time_point(std::chrono::nanoseconds((t.tv_sec * std::nano::den) + t.tv_nsec));
    }

    static const bool is_steady = false;

    static time_t to_time_t(time_point tp)
    {
        return tp.time_since_epoch().count() / std::nano::den;
    }

    static time_point from_time_t(time_t t)
    {
        return time_point(std::chrono::nanoseconds(t * std::nano::den));
    }
};
} // namespace seanerbus::time
