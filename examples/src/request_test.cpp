// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/connection.hpp>
#include <seanerbus/client/simple_event_loop.hpp>
#include <seanerbus/msg/helpers.hpp>

#include <iostream>

#include <capnp/message.h>

extern "C"
{
#include <unistd.h>
}

namespace
{
void req_handler(seanerbus::client::Connection& conn, const seanerbus::Message& msg)
{
    if (seanerbus::msg::is_payload_type<HelloWorldResV1>(msg.payload.first))
    {
        std::cerr << "Got unknown return message type!" << std::endl;
        return;
    }

    capnp::MallocMessageBuilder msg_builder;

    seanerbus::msg::initMessageBuilderFromVec(msg_builder, msg.payload.second);

    ::HelloWorldResV1::Reader rd = msg_builder.getRoot<::HelloWorldResV1>();

    std::cout << "Got answer to request: " << rd.getMsg().cStr() << std::endl;

    conn.shutdown();
}
} // namespace

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::cerr << "./request_test UUID" << std::endl;
        return -1;
    }
    auto addr = seanerbus::Address{ seanerbus::Uuid{ argv[1] } };

    // Connect to the server.
    seanerbus::client::Connection conn("localhost", "5398");

    capnp::MallocMessageBuilder msg_builder;

    ::HelloWorldReqV1::Builder bd = msg_builder.initRoot<::HelloWorldReqV1>();

    bd.setMsg("Hello World");

    auto res = capnp::messageToFlatArray(msg_builder);
    conn.request(addr, seanerbus::msg::to_payload_pair(::HelloWorldReqV1::TYPE, res), req_handler);

    seanerbus::client::SimpleEventLoop sel(conn);

    sel.run();

    return 0;
}
