// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/client/connection.hpp>
#include <seanerbus/msg/message.hpp>
#include <seanerbus/name.hpp>
#include <seanerbus/query.hpp>

#include <map>
#include <string>
#include <tuple>
#include <vector>

namespace seanerbus::resolve
{

/**
 * Result of a resolve operation
 */
class ResolveResult
{
public:
    ResolveResult(Query query, const std::vector<msg::Entity>& entities,
                  const std::vector<std::map<std::string, std::string>>& resolved_terms)
    : query_(std::move(query)), entities_(entities), resolved_terms_(resolved_terms)
    {
    }

    /**
     * Entities that match the given query
     */
    std::vector<msg::Entity> entities()
    {
        return entities_;
    }

    /**
     * If the query contained wildcard terms, e.g. cpu=*, then the name service
     * will resolve those.
     *
     * This function returns a map from Entity to Name.
     *
     * For every Entity that matches the query, the result gives the Name with the wildcards
     * replaced with the actual value for that key for that Name.
     */
    std::map<msg::Entity, Name> resolved_names()
    {
        std::map<msg::Entity, Name> result;
        for (size_t i = 0; i < entities_.size(); i++)
        {
            auto resolved_terms_for_entity = resolved_terms_[i];
            auto resolved_name = query_.query_pairs();

            for (const auto& term : resolved_terms_for_entity)
            {
                resolved_name[term.first] = term.second;
            }
            result.emplace(std::piecewise_construct, std::forward_as_tuple(entities_[i]),
                           std::forward_as_tuple(Name(resolved_name)));
        }

        return result;
    }

    /**
     * The query that was answered by this resolve request
     */
    Query query()
    {
        return query_;
    }

private:
    Query query_;
    std::vector<msg::Entity> entities_;
    std::vector<std::map<std::string, std::string>> resolved_terms_;
};

/**
 * Resolves a name (e.g. {{"service", "time_series_db"}}) to a list
 * of entities (e.g. {"46703055-ebbb-470a-8d89-6c006fd76ce5"})
 *
 * For this, the naming server needs to run.
 *
 * A single resolve can lead to many returned entities:
 *
 * If for example {{"node" : "*"}} is requested to be resolved, this will give every entity of
 * every node (If such thing is defined in the naming service)
 *
 * @param conn Connection to use for this resolve request.
 * @param query The query to be resolved
 * @param on_resolve callback to be called when the resolve has finished
 */
void resolve(client::Connection& conn, const Query& query,
             std::function<void(client::Connection&, Expected<ResolveResult, Error>)> on_resolve);

/**
 * Does the inverse of resolve: translates an entity (e.g. "46703055-ebbb-470a-8d89-6c006fd76ce5")
 * back to a name (e.g. {{"service", "time_series_db"}}
 *
 * For this, the naming server needs to run.
 *
 * @param conn Connection to use for this request.
 * @param entity Entity to get the name of
 * @param on_rev_resolve  callback to call with
 * the result of the reverse resolve.
 *
 */
void reverse_resolve(
    client::Connection& conn, const msg::Entity& entity,
    std::function<void(client::Connection&, Expected<Name, Error>)> on_rev_resolve);

/**
 * Registers a name to entity mapping with the naming server.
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
 * @param name The name to associate with the entity
 * @param entity The entity to associate with the name
 * @param on_register_resolve callback to call after the registration.
 */
void register_resolve(
    client::Connection& conn, const Name& name, const msg::Entity& entity,
    std::function<void(client::Connection&, Expected<void, Error>)> on_register_resolve);

/**
 * Unregisters a name -> entity mapping.
 *
 * After unregister_resolve is called, any name that resolved to this entity, will not resolve to it
 * anymore
 *
 * @param entity The entity to unregister.
 * @param on_unregister_resolve  callback to call after the unregistration.
 */
void unregister_resolve(
    client::Connection& conn, const msg::Entity& entity,
    std::function<void(client::Connection&, Expected<void, Error>)> on_unregister_resolve);
} // namespace seanerbus::helpers
