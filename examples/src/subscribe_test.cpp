// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/connection.hpp>
#include <seanerbus/client/simple_event_loop.hpp>
#include <seanerbus/msg/helpers.hpp>

#include <iostream>

namespace
{
void sub_handler(seanerbus::client::Connection& conn [[maybe_unused]],
                 const seanerbus::Message& message)
{
    // Check the payload type if we are really dealing with a TimeValueV1 message.
    //
    // TODO: The name of this enum could be nicer.
    //
    if (!seanerbus::msg::is_payload_type<TimeValueV1>(message.payload.first))
    {
        capnp::MallocMessageBuilder msg_builder;

        seanerbus::msg::initMessageBuilderFromVec(msg_builder, message.payload.second);

        ::TimeValueV1::Reader rd = msg_builder.getRoot<::TimeValueV1>();
        std::cout << "time=" << rd.getTime() << ", value=" << rd.getValue() << std::endl;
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
    seanerbus::client::Connection conn("localhost", "5398");

    // Subscribe to the Address given on the command line.
    conn.subscribe(seanerbus::Address{ seanerbus::Uuid{ argv[1] } }, sub_handler);

    // Run the main loop, reading for messages.
    seanerbus::client::SimpleEventLoop sel(conn);
    sel.run();
}
