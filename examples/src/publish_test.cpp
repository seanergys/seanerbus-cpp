// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/connection.hpp>
#include <seanerbus/msg/time_value_v1.hpp>

#include <iostream>

#include <unistd.h>

#include "seanerbus/client/simple_event_loop.hpp"
#include "seanerbus/internal/message.hpp"

uint64_t tick = 0;
double value = 0.0;

seanerbus::Address addr;

void on_publish(seanerbus::client::Connection& conn, seanerbus::client::ConnectionError)
{
    seanerbus::msg::TimeValueV1 tv{ tick, value };
    conn.publish(addr, tv.to_capnp(), on_publish);
    std::cout << "Publishing time=" << tick << ", value=" << value << std::endl;
    sleep(1);
    tick++;
    value++;
}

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

    on_publish(conn, seanerbus::client::ConnectionError());

    seanerbus::client::SimpleEventLoop(conn).run();
}
