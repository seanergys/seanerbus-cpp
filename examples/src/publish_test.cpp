// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/time_series.hpp>

#include <iostream>

#include <unistd.h>

#include "seanerbus/client/simple_event_loop.hpp"
#include "seanerbus/internal/message.hpp"

namespace
{
uint64_t tick = 0;
double value = 0.0;

seanerbus::Address addr;

void on_publish(seanerbus::client::Connection& conn, seanerbus::client::ConnectionError err)
{
    sleep(1);
    tick++;
    value++;

    std::cout << "Publishing time=" << tick << ", value=" << value << std::endl;
    seanerbus::helpers::publish_time_value(conn, addr, tick, value, &on_publish);
}
} // namespace
int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::cerr << "./publish_test UUID" << std::endl;
        return -1;
    }

    // Connect to the server.
    seanerbus::client::Connection conn("localhost", "5398");

    addr = seanerbus::Address{ seanerbus::Uuid{ argv[1] } };

    on_publish(conn, seanerbus::client::ConnectionError::make_ok());

    seanerbus::client::SimpleEventLoop(conn).run();
}
