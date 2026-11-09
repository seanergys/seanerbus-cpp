// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/time_series.hpp>

#include <iostream>
#include <string>

#include <unistd.h>

#include "seanerbus/client/simple_event_loop.hpp"
#include "seanerbus/helpers/noexcept.hpp"
#include "seanerbus/helpers/resolve.hpp"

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

void do_publish(seanerbus::client::Connection& conn)
{
    // Publish the first value
    auto tp = seanerbus::time::clock::now();
    std::cout << "Publishing first time=" << tp.time_since_epoch().count() << ", value=" << value
              << std::endl;
    seanerbus::time_series::publish_time_value(conn, entity, seanerbus::time::clock::now(), value,
                                               &on_publish);
}

void on_resolve(seanerbus::client::Connection& conn,
                seanerbus::Expected<seanerbus::resolve::ResolveResult, seanerbus::Error> res)
{
    if (!res.ok())
    {
        conn.shutdown(
            { seanerbus::Error(fmt::format("Resolving failed: {}", res.unwrap_error().what())) });
        return;
    }

    auto resolve_result = res.unwrap_ok();

    if (resolve_result.entities().size() != 1)
    {
        conn.shutdown({ seanerbus::Error(fmt::format(
            "Expected exactly one entity to publish to as a result of resolving {}, got {} instead",
            resolve_result.query().as_string(), resolve_result.entities().size())) });
        return;
    }

    entity = resolve_result.entities()[0];

    do_publish(conn);
}
} // namespace
int main(int argc, char** argv)
{
    if (argc < 3)
    {
        std::cerr << "./publish_test name KEY VALUE [KEY VALUE] [...]" << std::endl;
        std::cerr << "or:" << std::endl;
        std::cerr << "./publish_test entity ENTITY" << std::endl;
        return -1;
    }

    // Connect to the server.
    seanerbus::client::Connection conn("seanerbroker://localhost:5398",
                                       "seanerbroker://localhost:5398");
    // The user can either give the arguments entity and an entity or
    // name and key-value pairs
    if (std::string(argv[1]) == "entity")
    {
        std::cerr << argv[2] << std::endl;
        entity = seanerbus::msg::Entity{ seanerbus::msg::Uuid{ argv[2] } };
        do_publish(conn);
    }
    else
    {
        if (argc % 2 != 0)
        {
            std::cerr
                << "Last name key-value pair is not complete, got an uneven number of arguements!"
                << std::endl;
        }

        std::map<std::string, std::string> name;

        for (int i = 2; i < argc; i = i + 2)
        {
            name[argv[i]] = argv[i + 1];
        }
        seanerbus::resolve::resolve(conn, seanerbus::Query(name), on_resolve);
    }

    seanerbus::client::SimpleEventLoop sl(conn);
    sl.run();
    if (!conn.result().ok())
    {
        std::cerr << "publish_test failed: " << conn.result().get_error().what();
    }
}
