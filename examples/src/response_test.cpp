// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/connection.hpp>
#include <seanerbus/client/simple_event_loop.hpp>
#include <seanerbus/msg/helpers.hpp>

#include <iostream>
#include <stdexcept>

#include <capnp/message.h>
#include <unistd.h>

namespace
{
void res_handler(seanerbus::client::Connection& conn, const seanerbus::Message& msg)
{
    if (msg.type != ::Message::MessageType::REQUEST)
    {
        throw std::runtime_error("Got something else than a request!");
    }

    if (seanerbus::msg::is_payload_type<HelloWorldReqV1>(msg.payload.first))
    {
        throw std::runtime_error("Got something else than a HelloWorldReqV1!");
    }

    capnp::MallocMessageBuilder msg_builder;

    seanerbus::msg::initMessageBuilderFromVec(msg_builder, msg.payload.second);

    ::HelloWorldReqV1::Reader rd = msg_builder.getRoot<::HelloWorldReqV1>();

    std::cout << "Got incoming HelloWorldReqV1: " << rd.getMsg().cStr() << std::endl;

    ::HelloWorldResV1::Builder bd = msg_builder.initRoot<::HelloWorldResV1>();

    bd.setMsg(std::string("Thank you for your \"") + rd.getMsg().cStr() + std::string("\""));

    auto res = capnp::messageToFlatArray(msg_builder);

    conn.respond_to(msg, seanerbus::msg::to_payload_pair(::HelloWorldResV1::TYPE, res));
}
} // namespace

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::cerr << "./publish_test UUID" << std::endl;
        return -1;
    }
    auto addr = seanerbus::Address{ seanerbus::Uuid{ argv[1] } };

    // Connect to the server.
    seanerbus::client::Connection conn("localhost", "5398");

    conn.register_endpoint(addr, res_handler);

    seanerbus::client::SimpleEventLoop sel(conn);
    sel.run();

    return 0;
}
