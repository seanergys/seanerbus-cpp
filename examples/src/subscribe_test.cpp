// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/connection.hpp>
#include <seanerbus/client/simple_event_loop.hpp>
#include <seanerbus/helpers/noexcept.hpp>

#include <iostream>

namespace
{
void sub_handler(seanerbus::client::Connection& conn,
                 seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error> res)
{
    if (!res.ok())
    {
        conn.shutdown(seanerbus::Unexpected(res.unwrap_error()));
        return;
    }

    const auto& message = res.unwrap_ok();
    // Check the payload type if we are really dealing with a TimeValueV1 message.
    //
    // TODO: The name of this enum could be nicer.
    //
    if (message.payload_type() == TimeValueV1::TYPE)
    {
        auto msg = std::move(
            seanerbus::msg::MessageReader<TimeValueV1>::from_msg(res.unwrap_ok()).unwrap_ok());

        std::cout << "time=" << msg.reader().getTime() << ", value=" << msg.reader().getValue()
                  << std::endl;
    }
    else
    {
        throw std::runtime_error("Got unexpected message type!");
    }
}
} // namespace

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::cerr << "./subscribe_test UUID" << std::endl;
        return -1;
    }

    // Connect to the server.
    seanerbus::client::Connection conn("seanerbroker://localhost:5398",
                                       "seanerbroker://localhost:5398");

    // Subscribe to the Entity given on the command line.
    conn.subscribe(seanerbus::msg::Entity{ seanerbus::msg::Uuid{ argv[1] } }, sub_handler);

    // Run the main loop, reading for messages.
    seanerbus::client::SimpleEventLoop sel(conn);

    sel.run();

    if (!conn.result().ok())
    {
        std::cerr << "Subscribing failed: " << conn.result().get_error().what();
        return -1;
    }

    return 0;
}
