// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/connection.hpp>
#include <seanerbus/client/simple_event_loop.hpp>
#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <iostream>

#include <capnp/message.h>

#include "seanerbus/msg/msg.capnp.h"

extern "C"
{
#include <unistd.h>
}

namespace
{
void req_handler(seanerbus::client::Connection& conn,
                 seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error> res)
{

    if (!res.ok())
    {
        auto err = res.unwrap_error();
        std::cerr << "Failed to listen for requests: " << err.what() << std::endl;
        conn.shutdown(seanerbus::Unexpected(err));
        return;
    }

    auto msg = std::move(res.unwrap_ok());

    if (msg.payload_type() != HelloWorldResV1::TYPE)
    {
        std::cerr << "Got unknown return message type!" << std::endl;
        return;
    }

    auto rd_res = seanerbus::msg::MessageReader<HelloWorldResV1>::from_msg(msg);

    if (!rd_res.ok())
    {
        std::cerr << "Failed to decode message as HelloWorldReqV1: "
                  << rd_res.unwrap_error().what();
        conn.shutdown();
        return;
    }

    auto rd = std::move(rd_res.unwrap_ok());

    std::cout << "Got answer to request: " << rd.reader().getMsg().cStr() << std::endl;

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
    auto entity = seanerbus::msg::Entity{ seanerbus::msg::Uuid{ argv[1] } };

    // Connect to the server.
    seanerbus::client::Connection conn("seanerbroker://localhost:5398",
                                       "seanerbroker://localhost:5398");

    seanerbus::msg::MessageBuilder<HelloWorldReqV1> bd;

    bd.builder().setMsg("Hello World");

    conn.request(bd.to_message(entity), req_handler);

    seanerbus::client::SimpleEventLoop sel(conn);

    sel.run();

    if (!conn.result().ok())
    {
        std::cerr << "./request_test failed: " << conn.result().get_error().what() << std::endl;
    }

    return 0;
}
