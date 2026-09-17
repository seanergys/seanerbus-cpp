// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/c/resolve.h>

#include <seanerbus/helpers/resolve.hpp>

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "internal.hpp"

namespace
{
std::map<std::string, std::string> copy_name_entries(const seanerbus_name_entry_t* name_entries,
                                                     size_t name_entry_count)
{
    std::map<std::string, std::string> name;
    for (size_t i = 0; i < name_entry_count; ++i)
    {
        const auto& entry = name_entries[i];
        name.emplace(std::string{ entry.key.data, entry.key.size },
                     std::string{ entry.value.data, entry.value.size });
    }
    return name;
}

void invoke_completion_callback(seanerbus_connection_t* connection,
                                seanerbus_completion_callback_t callback, void* user_data,
                                const seanerbus::Expected<void, seanerbus::Error>& result)
{
    if (result.ok())
    {
        callback(connection, SEANERBUS_STATUS_OK, nullptr, user_data);
        return;
    }

    std::optional<seanerbus_error_t> error;
    try
    {
        error.emplace(seanerbus_error_t{ result.get_error() });
    }
    catch (const std::exception& e)
    {
        seanerbus::c::invoke_exception_callback(
            [connection, callback, user_data](seanerbus_status_t status,
                                              const seanerbus_error_t* error) {
                callback(connection, status, error, user_data);
            },
            e.what());
        return;
    }
    callback(connection, SEANERBUS_STATUS_BACKEND_ERROR, &error.value(), user_data);
}

void invoke_resolve_callback(
    seanerbus_connection_t* connection, seanerbus_resolve_callback_t callback, void* user_data,
    const seanerbus::Expected<std::vector<seanerbus::msg::Entity>, seanerbus::Error>& result)
{
    if (!result.ok())
    {
        std::optional<seanerbus_error_t> error;
        try
        {
            error.emplace(seanerbus_error_t{ result.get_error() });
        }
        catch (const std::exception& e)
        {
            seanerbus::c::invoke_exception_callback(
                [connection, callback, user_data](seanerbus_status_t status,
                                                  const seanerbus_error_t* error) {
                    callback(connection, status, nullptr, 0, error, user_data);
                },
                e.what());
            return;
        }
        callback(connection, SEANERBUS_STATUS_BACKEND_ERROR, nullptr, 0, &error.value(), user_data);
        return;
    }

    std::vector<seanerbus_entity_t> entities;
    std::vector<const seanerbus_entity_t*> entity_pointers;
    try
    {
        const auto& resolved_entities = result.get_ok();
        entities.reserve(resolved_entities.size());
        entity_pointers.reserve(resolved_entities.size());

        for (const auto& entity : resolved_entities)
        {
            entities.emplace_back(seanerbus_entity_t{ entity });
        }
        for (const auto& entity : entities)
        {
            entity_pointers.emplace_back(&entity);
        }
    }
    catch (const std::exception& e)
    {
        seanerbus::c::invoke_exception_callback(
            [connection, callback, user_data](seanerbus_status_t status,
                                              const seanerbus_error_t* error) {
                callback(connection, status, nullptr, 0, error, user_data);
            },
            e.what());
        return;
    }
    callback(connection, SEANERBUS_STATUS_OK,
             entity_pointers.empty() ? nullptr : entity_pointers.data(), entity_pointers.size(),
             nullptr, user_data);
}

void invoke_reverse_resolve_callback(
    seanerbus_connection_t* connection, seanerbus_reverse_resolve_callback_t callback,
    void* user_data,
    const seanerbus::Expected<std::map<std::string, std::string>, seanerbus::Error>& result)
{
    if (!result.ok())
    {
        std::optional<seanerbus_error_t> error;
        try
        {
            error.emplace(seanerbus_error_t{ result.get_error() });
        }
        catch (const std::exception& e)
        {
            seanerbus::c::invoke_exception_callback(
                [connection, callback, user_data](seanerbus_status_t status,
                                                  const seanerbus_error_t* error) {
                    callback(connection, status, nullptr, 0, error, user_data);
                },
                e.what());
            return;
        }
        callback(connection, SEANERBUS_STATUS_BACKEND_ERROR, nullptr, 0, &error.value(), user_data);
        return;
    }

    struct NameEntryStorage
    {
        std::string key;
        std::string value;
    };

    std::vector<NameEntryStorage> storage;
    std::vector<seanerbus_name_entry_t> name_entries;
    try
    {
        const auto& resolved_name = result.get_ok();
        storage.reserve(resolved_name.size());
        name_entries.reserve(resolved_name.size());

        for (const auto& [key, value] : resolved_name)
        {
            storage.push_back({ key, value });
        }
        for (const auto& entry : storage)
        {
            name_entries.push_back(seanerbus_name_entry_from_views(
                seanerbus_string_view_from_data(entry.key.data(), entry.key.size()),
                seanerbus_string_view_from_data(entry.value.data(), entry.value.size())));
        }
    }
    catch (const std::exception& e)
    {
        seanerbus::c::invoke_exception_callback(
            [connection, callback, user_data](seanerbus_status_t status,
                                              const seanerbus_error_t* error) {
                callback(connection, status, nullptr, 0, error, user_data);
            },
            e.what());
        return;
    }
    callback(connection, SEANERBUS_STATUS_OK, name_entries.empty() ? nullptr : name_entries.data(),
             name_entries.size(), nullptr, user_data);
}
} // namespace

seanerbus_name_entry_t seanerbus_name_entry_from_views(seanerbus_string_view_t key,
                                                       seanerbus_string_view_t value)
{
    return { key, value };
}

seanerbus_name_entry_t seanerbus_name_entry_from_c_strings(const char* key, const char* value)
{
    return seanerbus_name_entry_from_views(seanerbus_string_view_from_c_string(key),
                                           seanerbus_string_view_from_c_string(value));
}

seanerbus_status_t seanerbus_resolve(seanerbus_connection_t* connection,
                                     const seanerbus_name_entry_t* name_entries,
                                     size_t name_entry_count, seanerbus_resolve_callback_t callback,
                                     void* user_data, seanerbus_error_t** out_error)
{
    if (connection == nullptr || callback == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    if (name_entry_count > 0 && name_entries == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < name_entry_count; ++i)
    {
        if (name_entries[i].key.data == nullptr || name_entries[i].value.data == nullptr)
        {
            return SEANERBUS_STATUS_INVALID_ARGUMENT;
        }
    }

    return seanerbus::c::guard(out_error, [&] {
        auto name_map = copy_name_entries(name_entries, name_entry_count);
        seanerbus::resolve::resolve(
            connection->inner, name_map,
            [connection, callback, user_data](
                seanerbus::client::Connection&,
                const seanerbus::Expected<std::vector<seanerbus::msg::Entity>, seanerbus::Error>&
                    result) { invoke_resolve_callback(connection, callback, user_data, result); });
    });
}

seanerbus_status_t seanerbus_reverse_resolve(seanerbus_connection_t* connection,
                                             const seanerbus_entity_t* entity,
                                             seanerbus_reverse_resolve_callback_t callback,
                                             void* user_data, seanerbus_error_t** out_error)
{
    if (connection == nullptr || entity == nullptr || callback == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        seanerbus::resolve::reverse_resolve(
            connection->inner, entity->inner,
            [connection, callback, user_data](
                seanerbus::client::Connection&,
                const seanerbus::Expected<std::map<std::string, std::string>, seanerbus::Error>&
                    result) {
                invoke_reverse_resolve_callback(connection, callback, user_data, result);
            });
    });
}

seanerbus_status_t seanerbus_register_resolve(seanerbus_connection_t* connection,
                                              const seanerbus_name_entry_t* name_entries,
                                              size_t name_entry_count,
                                              const seanerbus_entity_t* entity,
                                              seanerbus_completion_callback_t callback,
                                              void* user_data, seanerbus_error_t** out_error)
{
    if (connection == nullptr || entity == nullptr || callback == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    if (name_entry_count > 0 && name_entries == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < name_entry_count; ++i)
    {
        if (name_entries[i].key.data == nullptr || name_entries[i].value.data == nullptr)
        {
            return SEANERBUS_STATUS_INVALID_ARGUMENT;
        }
    }

    return seanerbus::c::guard(out_error, [&] {
        auto name_map = copy_name_entries(name_entries, name_entry_count);
        seanerbus::resolve::register_resolve(
            connection->inner, name_map, entity->inner,
            [connection, callback,
             user_data](seanerbus::client::Connection&,
                        const seanerbus::Expected<void, seanerbus::Error>& result) {
                invoke_completion_callback(connection, callback, user_data, result);
            });
    });
}

seanerbus_status_t seanerbus_unregister_resolve(seanerbus_connection_t* connection,
                                                const seanerbus_entity_t* entity,
                                                seanerbus_completion_callback_t callback,
                                                void* user_data, seanerbus_error_t** out_error)
{
    if (connection == nullptr || entity == nullptr || callback == nullptr)
    {
        return SEANERBUS_STATUS_INVALID_ARGUMENT;
    }

    return seanerbus::c::guard(out_error, [&] {
        seanerbus::resolve::unregister_resolve(
            connection->inner, entity->inner,
            [connection, callback,
             user_data](seanerbus::client::Connection&,
                        const seanerbus::Expected<void, seanerbus::Error>& result) {
                invoke_completion_callback(connection, callback, user_data, result);
            });
    });
}
