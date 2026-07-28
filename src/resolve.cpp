// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/helpers/resolve.hpp>

#include <seanerbus/msg/helpers.hpp>

#include <stdexcept>

#include "seanerbus/client/connection.hpp"

namespace seanerbus::helpers
{
namespace
{
void resolve_res_fn(
    seanerbus::client::Connection& conn, const seanerbus::Message& msg,
    const std::function<void(client::Connection&, std::vector<Address>)>& on_resolve)
{
    if (msg.payload.first != static_cast<uint64_t>(::MessageTypes::RESOLVE_RES_V1))
    {
        throw std::runtime_error(
            fmt::format("In resolve(): Expected RESOLVE_RES_V1, got {} instead",
                        msg::payload_type_to_str(msg.payload.first)));
    }

    const seanerbus::msg::ResolveResV1 response(msg.payload);

    on_resolve(conn, response.addrs);
}
} // namespace

void resolve(client::Connection& conn, const std::map<std::string, std::string>& name,
             const std::function<void(client::Connection&, std::vector<Address>)>& on_resolve)
{
    try
    {
        auto payload = seanerbus::msg::ResolveReqV1(name).to_capnp();

        conn.request(seanerbus::Address::locator(), payload,
                     [&on_resolve](client::Connection& conn, const seanerbus::Message& msg) {
                         resolve_res_fn(conn, msg, on_resolve);
                     });
    }
    catch (std::exception& e)
    {
        throw std::runtime_error(
            fmt::format("Failed to resolve {}: {}", msg::name_map_to_str(name), e.what()));
    }
}

namespace
{
void reverse_resolve_res_fn(
    client::Connection& conn, const seanerbus::Message& msg,
    const std::function<void(client::Connection&, std::map<std::string, std::string>)>&
        on_rev_resolve)
{
    if (msg.payload.first != static_cast<uint64_t>(::MessageTypes::REVERSE_RESOLVE_RES_V1))
    {
        throw std::runtime_error(
            fmt::format("In reverse_resolve(): Expected REVERSE_RESOLVE_RES_V1, got {} instead",
                        msg::payload_type_to_str(msg.payload.first)));
    }

    const seanerbus::msg::ReverseResolveResV1 response(msg.payload);

    on_rev_resolve(conn, response.name);
}
} // namespace

void reverse_resolve(client::Connection& conn, const Address& addr,
                     const std::function<void(client::Connection&,
                                              std::map<std::string, std::string>)>& on_rev_resolve)
{
    auto payload = seanerbus::msg::ReverseResolveReqV1(addr).to_capnp();

    conn.request(seanerbus::Address::locator(), payload,
                 [&on_rev_resolve](client::Connection& conn, const seanerbus::Message& msg) {
                     reverse_resolve_res_fn(conn, msg, on_rev_resolve);
                 });
}

namespace
{
void register_resolve_res_fn(
    client::Connection& conn, const seanerbus::Message& msg,
    const std::function<void(client::Connection&, bool, std::string)>& on_register_resolve)
{
    if (msg.payload.first != static_cast<uint64_t>(::MessageTypes::REGISTER_RESOLVE_RES_V1))
    {
        throw std::runtime_error(
            fmt::format("In register_resolve(): Expected REGISTER_RESOLVE_RES_V1, got {} instead",
                        msg::payload_type_to_str(msg.payload.first)));
    }

    const seanerbus::msg::RegisterResolveResV1 response(msg.payload);

    on_register_resolve(conn, response.success, response.err_msg);
}
} // namespace

void register_resolve(
    client::Connection& conn, const std::map<std::string, std::string>& name, const Address& addr,
    const std::function<void(client::Connection&, bool, std::string)>& on_register_resolve)
{
    try
    {
        auto payload = seanerbus::msg::RegisterResolveReqV1(name, addr).to_capnp();

        conn.request(
            seanerbus::Address::locator(), payload,
            [&on_register_resolve](client::Connection& conn, const seanerbus::Message& msg) {
                register_resolve_res_fn(conn, msg, on_register_resolve);
            });
    }
    catch (std::exception& e)
    {
        throw std::runtime_error(fmt::format("Failed to register name {} for address {}: {}",
                                             msg::name_map_to_str(name), addr.as_string(),
                                             e.what()));
    }
}

namespace
{
void unregister_resolve_res_fn(
    client::Connection& conn, const seanerbus::Message& msg,
    const std::function<void(client::Connection&, bool, std::string)>& on_unregister_resolve)
{
    if (msg.payload.first != static_cast<uint64_t>(::MessageTypes::UNREGISTER_RESOLVE_RES_V1))
    {
        throw std::runtime_error(fmt::format(
            "In unregister_resolve(): Expected UNREGISTER_RESOLVE_RES_V1, got {} instead",
            msg::payload_type_to_str(msg.payload.first)));
    }

    const seanerbus::msg::UnregisterResolveResV1 response(msg.payload);

    on_unregister_resolve(conn, response.success, response.err_msg);
}
} // namespace

void unregister_resolve(
    client::Connection& conn, const Address& addr,
    const std::function<void(client::Connection&, bool, std::string)>& on_unregister_resolve)
{
    auto payload = seanerbus::msg::UnregisterResolveReqV1(addr).to_capnp();

    conn.request(seanerbus::Address::locator(), payload,
                 [&on_unregister_resolve](client::Connection& conn, const seanerbus::Message& msg) {
                     unregister_resolve_res_fn(conn, msg, on_unregister_resolve);
                 });

    seanerbus::client::SimpleEventLoop loop(conn);
    loop.run();
    conn.reset_shutdown();
}
} // namespace seanerbus::helpers
