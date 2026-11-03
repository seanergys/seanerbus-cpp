// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/time_series.hpp>

#include <iostream>

#include <unistd.h>

#include "seanerbus/client/simple_event_loop.hpp"
#include "seanerbus/helpers/noexcept.hpp"

namespace
{
double value = 0.0;

seanerbus::msg::Entity entity;

void on_publish(seanerbus::client::Connection& conn,
                seanerbus::Expected<void, seanerbus::Error> err)
{
    if (!err.ok())
    {
        std::cerr << "Publishing failed: {}" << err.unwrap_error().what();
        conn.shutdown();
        return;
    }
    sleep(1);
    value++;

    auto tp = seanerbus::time::clock::now();
    std::cout << "Publishing time=" << tp.time_since_epoch().count() << ", value=" << value
              << std::endl;
    seanerbus::time_series::publish_time_value(conn, entity, seanerbus::time::clock::now(), value,
                                               &on_publish);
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
    seanerbus::client::Connection conn("seanerbroker://localhost:5398",
                                       "seanerbroker://localhost:5398");

    entity = seanerbus::msg::Entity{ seanerbus::msg::Uuid{ argv[1] } };

    on_publish(conn, seanerbus::Expected<void, seanerbus::Error>());

    seanerbus::client::SimpleEventLoop sl(conn);

    sl.run();
    if (!conn.result().ok())
    {
        std::cerr << "publish_test failed: " << conn.result().get_error().what();
    }
}
