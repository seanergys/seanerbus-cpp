// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/connection.hpp>
#include <seanerbus/client/simple_event_loop.hpp>

#include <iostream>

#include <capnp/message.h>
#include <unistd.h>

namespace
{
void res_handler(seanerbus::client::Connection& conn,
                 seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error> res)
{
    if (!res.ok())
    {
        std::cerr << "Failed to listen for requests: " << res.unwrap_error().what();
        conn.shutdown();
        return;
    }

    auto msg = res.unwrap_ok();

    if (msg.payload_type() != HelloWorldReqV1::TYPE)
    {
        std::cerr << "Got something else than a HelloWorldReqV1, ignoring!";
        return;
    }

    auto rd_res = seanerbus::msg::MessageReader<HelloWorldReqV1>::from_msg(msg);

    if (!rd_res.ok())
    {
        std::cerr << "Could not parse message as HelloWorldReqV1: " << rd_res.unwrap_error().what();
        return;
    }
    auto rd = rd_res.unwrap_ok();

    std::cout << "Got incoming HelloWorldReqV1: " << rd.reader().getMsg().cStr() << std::endl;

    auto bd = seanerbus::msg::MessageBuilder<HelloWorldResV1>();

    bd.builder().setMsg(std::string("Thank you for your \"") + rd.reader().getMsg().cStr() +
                        std::string("\""));

    conn.respond_to(msg, bd.to_message(msg.entity()));
}
} // namespace

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::cerr << "./response_test UUID" << std::endl;
        return -1;
    }
    auto entity = seanerbus::msg::Entity{ seanerbus::msg::Uuid{ argv[1] } };

    // Connect to the server.
    seanerbus::client::Connection conn("seanerbroker://localhost:5398",
                                       "seanerbroker://localhost:5398");

    conn.register_endpoint(entity, res_handler);

    seanerbus::client::SimpleEventLoop sel(conn);

    sel.run();

    if (!conn.result().ok())
    {
        std::cerr << "Error while running response_test: " << conn.result().get_error().what();
    }

    return 0;
}
