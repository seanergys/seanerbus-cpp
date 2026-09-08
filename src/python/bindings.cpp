// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/client/connection.hpp>
#include <seanerbus/helpers/noexcept.hpp>
#include <seanerbus/msg/message.hpp>

#include <nanobind/nanobind.h>
#include <nanobind/stl/function.h>
#include <nanobind/stl/string.h>

namespace nb = nanobind;

template class seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error>;

void subscribe_wrapper(
    seanerbus::client::Connection* conn, seanerbus::msg::Address addr,
    const std::function<void(seanerbus::client::Connection*,
                             seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error>)>& cb)
{
    seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error> foo =
        seanerbus::Unexpected(seanerbus::Error("FOOBAR"));
    conn->subscribe(addr, [cb](auto& conn, auto res) { cb(&conn, res); });
}

void register_endpoint_wrapper(
    seanerbus::client::Connection* conn, seanerbus::msg::Address addr,
    const std::function<void(seanerbus::client::Connection*,
                             seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error>)>& cb)
{
    seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error> foo =
        seanerbus::Unexpected(seanerbus::Error("FOOBAR"));
    conn->register_endpoint(addr, [cb](auto& conn, auto res) { cb(&conn, res); });
}

void publish_wrapper(seanerbus::client::Connection* conn, seanerbus::msg::Message msg,
                     std::function<void(seanerbus::client::Connection*,
                                        seanerbus::Expected<void, seanerbus::Error>)>& cb)
{
    conn->publish(msg, [cb](auto& conn, auto res) { cb(&conn, res); });
}

void respond_to_wrapper(seanerbus::client::Connection* conn, seanerbus::msg::Message responding_to,
                        seanerbus::msg::Message msg,
                        std::function<void(seanerbus::client::Connection*,
                                           seanerbus::Expected<void, seanerbus::Error>)>& cb)
{
    conn->respond_to(responding_to, msg, [cb](auto& conn, auto res) { cb(&conn, res); });
}

void request_wrapper(
    seanerbus::client::Connection* conn, seanerbus::msg::Message msg,
    std::function<void(seanerbus::client::Connection*,
                       seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error>)>& cb)
{
    conn->request(msg, [cb](auto& conn, auto res) { cb(&conn, res); });
}

NB_MODULE(seanerbus_cpp_py_impl, m)
{
    nb::class_<seanerbus::client::Connection>(m, "Connection")
        .def(nb::init<std::string&, std::string&>())
        .def("get_fd", &seanerbus::client::Connection::get_fd)
        .def("subscribe", subscribe_wrapper)
        .def("publish", publish_wrapper)
        .def("request", request_wrapper)
        .def("respond_to", respond_to_wrapper)
        .def("register_endpoint", register_endpoint_wrapper)
        .def("handle", &seanerbus::client::Connection::handle);

    nb::class_<seanerbus::msg::Message>(m, "Message")
        .def("address", &seanerbus::msg::Message::address)
        .def("payload_type_as_int", &seanerbus::msg::Message::payload_type_as_int)
        .def("payload", [](seanerbus::msg::Message* msg) {
            auto res = msg->payload();
            return nb::bytes(res.data(), res.size());
        });

    nb::class_<seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error>>(m, "ExpectedMsg")
        .def(nb::init<seanerbus::msg::Message>())
        .def("unwrap_error",
             &seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error>::unwrap_error)
        .def("ok", &seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error>::ok)
        .def("unwrap_ok",
             &seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error>::unwrap_ok);

    nb::class_<seanerbus::Expected<void, seanerbus::Error>>(m, "ExpectedVoid")
        .def(nb::init())
        .def("unwrap_error", &seanerbus::Expected<void, seanerbus::Error>::unwrap_error)
        .def("ok", &seanerbus::Expected<void, seanerbus::Error>::ok)
        .def("unwrap_ok", &seanerbus::Expected<void, seanerbus::Error>::unwrap_ok);

    nb::class_<seanerbus::Error>(m, "Error").def("what", &seanerbus::Error::what);

    nb::class_<seanerbus::msg::Address>(m, "Address").def(nb::init<std::string&>());
}
