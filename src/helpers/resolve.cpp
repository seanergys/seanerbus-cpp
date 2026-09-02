// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/helpers/resolve.hpp>

#include <seanerbus/client/req_res/connection.hpp>

#include <capnp/message.h>
#include <seanerbus/msg/msg.capnp.h>

namespace seanerbus::resolve
{
namespace
{
void resolve_res_fn(
    seanerbus::client::req_res::Connection& conn, Expected<msg::Message, Error> res,
    const std::function<void(client::req_res::Connection&,
                             Expected<std::vector<msg::Address>, Error>)>& on_resolve)
{

    if (!res.ok())
    {
        on_resolve(conn, Unexpected(res.unwrap_error()));
    }
    auto msg_reader_res = msg::MessageReader<ResolveResV1>::from_msg(res.unwrap_ok());

    if (!msg_reader_res.ok())
    {
        on_resolve(conn, Unexpected(msg_reader_res.unwrap_error()));
    }

    auto msg_reader = msg_reader_res.unwrap_ok();
    std::vector<msg::Address> addrs;
    for (const auto& attr : msg_reader.reader().getMatchingInterfaces())
    {
        addrs.emplace_back(msg::Uuid(attr.getUpper(), attr.getLower()));
    }

    on_resolve(conn, std::move(addrs));
}
} // namespace

void resolve(client::req_res::Connection& conn, const std::map<std::string, std::string>& name,
             const std::function<void(client::req_res::Connection&,
                                      Expected<std::vector<msg::Address>, Error>)>& on_resolve)
{
    msg::MessageBuilder<ResolveReqV1> req;

    auto attr_bld = req.builder().initAttributes(name.size());

    int i = 0;
    for (const auto& kv : name)
    {
        attr_bld[i].setKey(kv.first);
        attr_bld[i].setValue(kv.second);

        i++;
    }

    conn.request(req.to_message(msg::Address::locator()), [&on_resolve](auto& conn, auto msg) {
        resolve_res_fn(conn, std::move(msg), on_resolve);
    });
}

namespace
{
void reverse_resolve_res_fn(
    client::req_res::Connection& conn, Expected<msg::Message, Error> msg,
    const std::function<void(client::req_res::Connection&,
                             Expected<std::map<std::string, std::string>, Error>)>& on_rev_resolve)
{

    if (!msg.ok())
    {
        on_rev_resolve(conn, Unexpected(msg.unwrap_error()));
    }
    auto msg_reader_res = msg::MessageReader<ReverseResolveResV1>::from_msg(msg.unwrap_ok());

    if (!msg_reader_res.ok())
    {
        on_rev_resolve(conn, Unexpected(msg.unwrap_error()));
    }

    auto msg_reader = msg_reader_res.unwrap_ok();
    std::map<std::string, std::string> name;
    for (const auto& attr : msg_reader.reader().getName())
    {
        name.emplace(attr.getKey(), attr.getValue());
    }
    on_rev_resolve(conn, std::move(name));
}
} // namespace

void reverse_resolve(
    client::req_res::Connection& conn, const msg::Address& addr,
    const std::function<void(client::req_res::Connection&,
                             Expected<std::map<std::string, std::string>, Error>)>& on_rev_resolve)
{

    msg::MessageBuilder<ReverseResolveReqV1> msg_builder;
    auto msg_addr = msg_builder.builder().initAddress();
    msg_addr.setLower(addr.u_.lower);
    msg_addr.setUpper(addr.u_.upper);

    conn.request(msg_builder.to_message(msg::Address::locator()),
                 [&on_rev_resolve](auto& conn, auto msg) {
                     reverse_resolve_res_fn(conn, std::move(msg), on_rev_resolve);
                 });
}

namespace
{
void register_resolve_res_fn(client::req_res::Connection& conn, Expected<msg::Message, Error> msg,
                             const std::function<void(client::req_res::Connection&,
                                                      Expected<void, Error>)>& on_register_resolve)
{

    if (!msg.ok())
    {
        on_register_resolve(conn, Unexpected(msg.unwrap_error()));
    }

    auto msg_reader_res = msg::MessageReader<RegisterResolveResV1>::from_msg(msg.unwrap_ok());

    if (!msg_reader_res.ok())
    {
        on_register_resolve(conn, Unexpected(msg.unwrap_error()));
    }

    auto msg_reader = msg_reader_res.unwrap_ok();

    if (msg_reader.reader().getSuccess())
    {
        on_register_resolve(conn, Expected<void, Error>());
    }
    {
        on_register_resolve(conn, Unexpected(Error(msg_reader.reader().getErrMsg().cStr())));
    }
}
} // namespace

void register_resolve(client::req_res::Connection& conn,
                      const std::map<std::string, std::string>& name, const msg::Address& addr,
                      const std::function<void(client::req_res::Connection&,
                                               Expected<void, Error>)>& on_register_resolve)
{

    msg::MessageBuilder<RegisterResolveReqV1> msg_builder;
    auto attr_bld = msg_builder.builder().initName(name.size());

    int i = 0;
    for (const auto& kv : name)
    {
        attr_bld[i].setKey(kv.first);
        attr_bld[i].setValue(kv.second);

        i++;
    }
    auto msg_addr = msg_builder.builder().initAddress();
    msg_addr.setLower(addr.u_.lower);
    msg_addr.setUpper(addr.u_.upper);

    conn.request(msg_builder.to_message(msg::Address::locator()),
                 [&on_register_resolve](auto& conn, auto msg) {
                     register_resolve_res_fn(conn, std::move(msg), on_register_resolve);
                 });
}

namespace
{
void unregister_resolve_res_fn(
    client::req_res::Connection& conn, Expected<msg::Message, Error> msg,
    const std::function<void(client::req_res::Connection&, Expected<void, Error>)>&
        on_unregister_resolve)
{
    if (!msg.ok())
    {
        on_unregister_resolve(conn, Unexpected(msg.unwrap_error()));
    }
    auto msg_reader_res = msg::MessageReader<UnregisterResolveResV1>::from_msg(msg.unwrap_ok());
    if (!msg_reader_res.ok())
    {
        on_unregister_resolve(conn, Unexpected(msg.unwrap_error()));
    }

    auto msg_reader = msg_reader_res.unwrap_ok();

    if (msg_reader.reader().getSuccess())
    {
        on_unregister_resolve(conn, Expected<void, Error>());
    }
    {
        on_unregister_resolve(conn, Unexpected(Error(msg_reader.reader().getErrMsg().cStr())));
    }
}
} // namespace

void unregister_resolve(client::req_res::Connection& conn, const msg::Address& addr,
                        const std::function<void(client::req_res::Connection&,
                                                 Expected<void, Error>)>& on_unregister_resolve)
{
    msg::MessageBuilder<::UnregisterResolveReqV1> msg_builder;

    auto msg_addr = msg_builder.builder().initAddress();
    msg_addr.setLower(addr.u_.lower);
    msg_addr.setUpper(addr.u_.upper);

    conn.request(msg_builder.to_message(msg::Address::locator()),
                 [&on_unregister_resolve](auto& conn, auto msg) {
                     unregister_resolve_res_fn(conn, std::move(msg), on_unregister_resolve);
                 });
}
} // namespace seanerbus::resolve
