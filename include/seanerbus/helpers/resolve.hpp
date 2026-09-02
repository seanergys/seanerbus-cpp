// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/client/req_res/connection.hpp>
#include <seanerbus/msg/message.hpp>

#include <map>
#include <string>

namespace seanerbus::resolve
{

/**
 * Resolves a name (e.g. {{"service", "time_series_db"}}) to a list
 * of addresses (e.g. {"46703055-ebbb-470a-8d89-6c006fd76ce5"})
 *
 * For this, the naming server needs to run.
 *
 * A single resolve can lead to many returned addresses:
 *
 * If for example {{"node" : "*"}} is requested to be resolved, this will give every address of
 * every node (If such thing is defined in the naming service)
 *
 * @param conn Connection to use for this resolve request.
 * @param name The name to be resolved
 * @param on_resolve callback to be called when the resolve has finished
 */
void resolve(client::req_res::Connection& conn, const std::map<std::string, std::string>& name,
             const std::function<void(client::req_res::Connection&,
                                      Expected<std::vector<msg::Address>, Error>)>& on_resolve);

/**
 * Does the inverse of resolve: translates an address (e.g. "46703055-ebbb-470a-8d89-6c006fd76ce5")
 * back to a name (e.g. {{"service", "time_series_db"}}
 *
 * For this, the naming server needs to run.
 *
 * @param conn Connection to use for this request.
 * @param addr Address to get the name of
 * @param on_rev_resolve  callback to call with
 * the result of the reverse resolve.
 *
 */
void reverse_resolve(
    client::req_res::Connection& conn, const msg::Address& addr,
    const std::function<void(client::req_res::Connection&,
                             Expected<std::map<std::string, std::string>, Error>)>& on_rev_resolve);

/**
 * Registers a name to address mapping with the naming server.
 *
 * For this, the naming server needs to run.
 *
 * If:
 *
 *      register({{"foo", "bar"}}, "46703055-ebbb-470a-8d89-6c006fd76ce5")
 *
 * is executed, then after that:
 *
 *      resolve({{"foo", "bar"}}) ->  "46703055-ebbb-470a-8d89-6c006fd76ce5"
 *
 *
 * @param name The name to associate with the address
 * @param addr The address to associate with the name
 * @param on_register_resolve callback to call after the registration.
 */
void register_resolve(client::req_res::Connection& conn,
                      const std::map<std::string, std::string>& name, const msg::Address& addr,
                      const std::function<void(client::req_res::Connection&,
                                               Expected<void, Error>)>& on_register_resolve);

/**
 * Unregisters a name -> address mapping.
 *
 * After unregister_resolve is called, any name that resolved to this addr, will not resolve to it
 * anymore
 *
 * @param addr The address to unregister.
 * @param on_unregister_resolve  callback to call after the unregistration.
 */
void unregister_resolve(client::req_res::Connection& conn, const msg::Address& addr,
                        const std::function<void(client::req_res::Connection&,
                                                 Expected<void, Error>)>& on_unregister_resolve);
} // namespace seanerbus::helpers
