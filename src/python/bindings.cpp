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

namespace
{
class PythonMessage : public seanerbus::msg::Message
{
public:
    PythonMessage(seanerbus::msg::Entity entity, uint64_t payload_type, nb::bytes payload)
    : seanerbus::msg::Message(entity, payload_type, bytes_to_vec(payload))
    {
    }

    PythonMessage(seanerbus::msg::Message&& msg) : seanerbus::msg::Message(std::move(msg))
    {
    }

    static std::vector<std::byte> bytes_to_vec(nb::bytes& payload)
    {
        std::vector<std::byte> vec;
        vec.resize(payload.size());
        memcpy(vec.data(), payload.data(), payload.size());
        return vec;
    }
};

void subscribe_wrapper(
    seanerbus::client::Connection* conn, seanerbus::msg::Entity entity,
    const std::function<void(seanerbus::client::Connection*,
                             seanerbus::Expected<PythonMessage, seanerbus::Error>)>& cb)
{
    conn->subscribe(entity, [cb](auto& conn, auto res) {
        if (res.ok())
        {
            cb(&conn, PythonMessage(res.unwrap_ok()));
        }
        else
        {
            cb(&conn, seanerbus::Unexpected(res.unwrap_error()));
        }
    });
}

void register_endpoint_wrapper(
    seanerbus::client::Connection* conn, seanerbus::msg::Entity entity,
    const std::function<void(seanerbus::client::Connection*,
                             seanerbus::Expected<PythonMessage, seanerbus::Error>)>& cb)
{
    conn->register_endpoint(entity, [cb](auto& conn, auto res) {
        if (res.ok())
        {
            cb(&conn, PythonMessage(res.unwrap_ok()));
        }
        else
        {
            cb(&conn, seanerbus::Unexpected(res.unwrap_error()));
        }
    });
}

// NOLINTBEGIN(performance-unnecessary-value-param)
//  Correct passing of references between Python and C++ is an art of its own.
//  Despite what your linter might say, all these pass-by-values are correct.
void publish_wrapper(seanerbus::client::Connection* conn, PythonMessage msg,
                     std::function<void(seanerbus::client::Connection*,
                                        seanerbus::Expected<void, seanerbus::Error>)>& cb)
{
    conn->publish(msg, [cb](auto& conn, auto res) { cb(&conn, res); });
}

void respond_to_wrapper(seanerbus::client::Connection* conn, PythonMessage responding_to,
                        PythonMessage msg,
                        std::function<void(seanerbus::client::Connection*,
                                           seanerbus::Expected<void, seanerbus::Error>)>& cb)
{
    conn->respond_to(responding_to, msg, [cb](auto& conn, auto res) { cb(&conn, res); });
}

void request_wrapper(seanerbus::client::Connection* conn, PythonMessage msg,
                     std::function<void(seanerbus::client::Connection*,
                                        seanerbus::Expected<PythonMessage, seanerbus::Error>)>& cb)
{
    conn->request(static_cast<seanerbus::msg::Message>(msg), [cb](auto& conn, auto res) {
        if (res.ok())
        {
            cb(&conn, PythonMessage(res.unwrap_ok()));
        }
        else
        {
            cb(&conn, seanerbus::Unexpected(res.unwrap_error()));
        }
    });
}

} // namespace

template class seanerbus::Expected<PythonMessage, seanerbus::Error>;
template class seanerbus::Expected<seanerbus::msg::Message, seanerbus::Error>;
// NOLINTBEGIN(cppcoreguidelines-pro-type-cstyle-cast)
// NOLINTBEGIN(misc-use-anonymous-namespace)
NB_MODULE(seanerbus_cpp_py_impl, m)
// NOLINTEND(misc-use-anonymous-namespace)
// NOLINTEND(cppcoreguidelines-pro-type-cstyle-cast)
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

    nb::class_<PythonMessage>(m, "Message")
        .def(nb::init<seanerbus::msg::Entity, uint64_t, nb::bytes>())
        .def("entity", &PythonMessage::entity)
        .def("payload_type_as_int", &PythonMessage::payload_type_as_int)
        .def("payload", [](PythonMessage* msg) {
            auto res = msg->payload();
            return nb::bytes(res.data(), res.size());
        });

    nb::class_<seanerbus::Expected<PythonMessage, seanerbus::Error>>(m, "ExpectedMsg")
        .def(nb::init<PythonMessage>())
        .def("unwrap_error", &seanerbus::Expected<PythonMessage, seanerbus::Error>::unwrap_error)
        .def("ok", &seanerbus::Expected<PythonMessage, seanerbus::Error>::ok)
        .def("unwrap_ok", &seanerbus::Expected<PythonMessage, seanerbus::Error>::unwrap_ok);

    nb::class_<seanerbus::Expected<void, seanerbus::Error>>(m, "ExpectedVoid")
        .def(nb::init())
        .def("unwrap_error", &seanerbus::Expected<void, seanerbus::Error>::unwrap_error)
        .def("ok", &seanerbus::Expected<void, seanerbus::Error>::ok)
        .def("unwrap_ok", &seanerbus::Expected<void, seanerbus::Error>::unwrap_ok);

    nb::class_<seanerbus::Error>(m, "Error").def("what", &seanerbus::Error::what);

    nb::class_<seanerbus::msg::Entity>(m, "Entity").def(nb::init<std::string&>());
}
// NOLINTEND(performance-unnecessary-value-param)
