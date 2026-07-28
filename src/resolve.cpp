// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/helpers/resolve.hpp>

#include <seanerbus/client/connection.hpp>
#include <seanerbus/msg/helpers.hpp>

#include <stdexcept>

#include <capnp/message.h>
#include <seanerbus/msg/msg.capnp.h>

namespace seanerbus::helpers
{
namespace
{
void resolve_res_fn(
    seanerbus::client::Connection& conn, const seanerbus::Message& msg,
    const std::function<void(client::Connection&, std::vector<Address>)>& on_resolve)
{
    if (!msg::is_payload_type<ResolveResV1>(msg.payload.first))
    {
        throw std::runtime_error(
            fmt::format("In resolve(): Expected RESOLVE_RES_V1, got {} instead",
                        msg::payload_type_to_str(msg.payload.first)));
    }

    capnp::MallocMessageBuilder msg_builder;

    msg::initMessageBuilderFromVec(msg_builder, msg.payload.second);

    ::ResolveResV1::Reader rd = msg_builder.getRoot<::ResolveResV1>();

    std::vector<Address> addrs;
    for (const auto& attr : rd.getMatchingInterfaces())
    {
        addrs.emplace_back(Uuid(attr.getUpper(), attr.getLower()));
    }

    on_resolve(conn, addrs);
}
} // namespace

void resolve(client::Connection& conn, const std::map<std::string, std::string>& name,
             const std::function<void(client::Connection&, std::vector<Address>)>& on_resolve)
{
    try
    {
        capnp::MallocMessageBuilder msg;

        ::ResolveReqV1::Builder tv_msg = msg.initRoot<::ResolveReqV1>();

        auto attr_bld = tv_msg.initAttributes(name.size());

        int i = 0;
        for (const auto& kv : name)
        {
            attr_bld[i].setKey(kv.first);
            attr_bld[i].setValue(kv.second);

            i++;
        }
        auto res = capnp::messageToFlatArray(msg);

        conn.request(seanerbus::Address::locator(), msg::to_payload_pair(::ResolveReqV1::TYPE, res),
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
    if (msg::is_payload_type<ReverseResolveResV1>(msg.payload.first))
    {
        throw std::runtime_error(
            fmt::format("In reverse_resolve(): Expected REVERSE_RESOLVE_RES_V1, got {} instead",
                        msg::payload_type_to_str(msg.payload.first)));
    }

    capnp::MallocMessageBuilder msg_builder;

    msg::initMessageBuilderFromVec(msg_builder, msg.payload.second);

    ::ReverseResolveResV1::Reader rd = msg_builder.getRoot<::ReverseResolveResV1>();

    std::map<std::string, std::string> name;
    for (const auto& attr : rd.getName())
    {
        name.emplace(attr.getKey(), attr.getValue());
    }
    on_rev_resolve(conn, name);
}
} // namespace

void reverse_resolve(client::Connection& conn, const Address& addr,
                     const std::function<void(client::Connection&,
                                              std::map<std::string, std::string>)>& on_rev_resolve)
{
    capnp::MallocMessageBuilder msg;

    ::ReverseResolveReqV1::Builder tv_msg = msg.initRoot<::ReverseResolveReqV1>();

    auto msg_addr = tv_msg.initAddress();
    msg_addr.setLower(addr.u_.lower);
    msg_addr.setUpper(addr.u_.upper);

    auto res = capnp::messageToFlatArray(msg);

    conn.request(seanerbus::Address::locator(),
                 msg::to_payload_pair(::ReverseResolveReqV1::TYPE, res),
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

    capnp::MallocMessageBuilder msg_builder;

    msg::initMessageBuilderFromVec(msg_builder, msg.payload.second);

    ::RegisterResolveResV1::Reader rd = msg_builder.getRoot<::RegisterResolveResV1>();

    on_register_resolve(conn, rd.getSuccess(), rd.getErrMsg().cStr());
}
} // namespace

void register_resolve(
    client::Connection& conn, const std::map<std::string, std::string>& name, const Address& addr,
    const std::function<void(client::Connection&, bool, std::string)>& on_register_resolve)
{
    try
    {
        capnp::MallocMessageBuilder msg;

        ::RegisterResolveReqV1::Builder tv_msg = msg.initRoot<::RegisterResolveReqV1>();

        auto attr_bld = tv_msg.initName(name.size());

        int i = 0;
        for (const auto& kv : name)
        {
            attr_bld[i].setKey(kv.first);
            attr_bld[i].setValue(kv.second);

            i++;
        }
        auto msg_addr = tv_msg.initAddress();
        msg_addr.setLower(addr.u_.lower);
        msg_addr.setUpper(addr.u_.upper);

        auto res = capnp::messageToFlatArray(msg);

        conn.request(
            seanerbus::Address::locator(), msg::to_payload_pair(::ReverseResolveReqV1::TYPE, res),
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
    if (msg::is_payload_type<UnregisterResolveResV1>(msg.payload.first))
    {
        throw std::runtime_error(fmt::format(
            "In unregister_resolve(): Expected UNREGISTER_RESOLVE_RES_V1, got {} instead",
            msg::payload_type_to_str(msg.payload.first)));
    }

    capnp::MallocMessageBuilder msg_builder;

    msg::initMessageBuilderFromVec(msg_builder, msg.payload.second);
    ::UnregisterResolveResV1::Reader rd = msg_builder.getRoot<::UnregisterResolveResV1>();

    on_unregister_resolve(conn, rd.getSuccess(), rd.getErrMsg());
}
} // namespace

void unregister_resolve(
    client::Connection& conn, const Address& addr,
    const std::function<void(client::Connection&, bool, std::string)>& on_unregister_resolve)
{
    capnp::MallocMessageBuilder msg;

    ::UnregisterResolveReqV1::Builder tv_msg = msg.initRoot<::UnregisterResolveReqV1>();

    auto msg_addr = tv_msg.initAddress();
    msg_addr.setLower(addr.u_.lower);
    msg_addr.setUpper(addr.u_.upper);

    auto res = capnp::messageToFlatArray(msg);

    conn.request(seanerbus::Address::locator(),
                 msg::to_payload_pair(::UnregisterResolveReqV1::TYPE, res),
                 [&on_unregister_resolve](client::Connection& conn, const seanerbus::Message& msg) {
                     unregister_resolve_res_fn(conn, msg, on_unregister_resolve);
                 });

    seanerbus::client::SimpleEventLoop loop(conn);
    loop.run();
    conn.reset_shutdown();
}
} // namespace seanerbus::helpers
