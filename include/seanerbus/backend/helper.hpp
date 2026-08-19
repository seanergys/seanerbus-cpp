// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <seanerbus/backend/pub_sub/connection.hpp>
#include <seanerbus/backend/req_res/connection.hpp>
#include <seanerbus/client/pub_sub/connection.hpp>
#include <seanerbus/client/req_res/connection.hpp>

#include <memory>

namespace seanerbus::backend
{

/**
 * Deduces the correct pub/sub backend from the scheme of the URL in endpoint
 * and then returns the correct backend implementation.
 *
 * @param conn The frontend connection object
 * @param endpoint The endpoint to connect the backend to
 */
std::unique_ptr<backend::pub_sub::Connection>
get_pub_sub_backend_for_url(client::pub_sub::Connection& conn, const std::string& endpoint);

/**
 * Deduces the correct req/res backend from the scheme of the URL in endpoint
 * and then returns the correct backend implementation.
 *
 * @param conn The frontend connection object
 * @param endpoint The endpoint to connect the backend to
 */
std::unique_ptr<backend::req_res::Connection>
get_req_res_backend_for_url(client::req_res::Connection& conn, const std::string& endpoint);
} // namespace seanerbus::backend
