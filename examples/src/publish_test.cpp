// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/pub_sub/connection.hpp>
#include <seanerbus/helpers/time_series.hpp>

#include <iostream>

#include <unistd.h>

#include "seanerbus/client/simple_event_loop.hpp"
#include "seanerbus/helpers/noexcept.hpp"

namespace
{
uint64_t tick = 0;
double value = 0.0;

seanerbus::msg::Address addr;

void on_publish(seanerbus::client::pub_sub::Connection& conn,
                seanerbus::Expected<void, seanerbus::Error> err)
{
    if (!err.ok())
    {
        std::cerr << "Publishing failed: {}" << err.unwrap_error().what();
        conn.shutdown();
        return;
    }
    sleep(1);
    tick++;
    value++;

    std::cout << "Publishing time=" << tick << ", value=" << value << std::endl;
    seanerbus::time_series::publish_time_value(conn, addr, tick, value, &on_publish);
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
    seanerbus::client::pub_sub::Connection conn("demobus://localhost:5398");

    addr = seanerbus::msg::Address{ seanerbus::msg::Uuid{ argv[1] } };

    on_publish(conn, seanerbus::Expected<void, seanerbus::Error>());

    seanerbus::client::SimpleEventLoop sl;

    sl.register_pub_sub_connection(conn);

    sl.run();
    if (!conn.result().ok())
    {
        std::cerr << "publish_test failed: " << conn.result().get_error().what();
    }
}
