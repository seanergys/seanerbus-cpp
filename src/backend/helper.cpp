// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/backend/helper.hpp>

#include <seanerbus/backend/pub_sub/demobus/connection.hpp>
#include <seanerbus/backend/pub_sub/mock/connection.hpp>
#include <seanerbus/backend/req_res/demobus/connection.hpp>
#include <seanerbus/backend/req_res/mock/connection.hpp>

#include <regex>

namespace seanerbus::backend
{
std::unique_ptr<backend::pub_sub::Connection>
get_pub_sub_backend_for_url(client::pub_sub::Connection& conn, const std::string& endpoint)
{
    // TODO: EVIL EVIL EVIL URL with regex parse bs.
    // Replace in the real release with:
    // real url parsing.
    const std::regex url_regex(R"((\w+)://.*)");

    std::smatch match;

    if (std::regex_match(endpoint, match, url_regex))
    {
        if (match[1] == "demobus")
        {
            return std::make_unique<backend::pub_sub::demobus::Connection>(endpoint, conn);
        }

        if (match[1] == "mock")
        {
            return std::make_unique<backend::pub_sub::mock::Connection>(conn);
        }

        throw std::runtime_error(fmt::format("Unknown transport: {}!", match[1].str()));
    }
    throw std::runtime_error(fmt::format("Cannot parse as URL: {}!", endpoint));
}

std::unique_ptr<backend::req_res::Connection>
get_req_res_backend_for_url(client::req_res::Connection& conn, const std::string& endpoint)
{
    // TODO: EVIL EVIL EVIL URL with regex parse bs.
    // Replace in the real release with:
    // real url parsing.
    const std::regex url_regex(R"((\w+)://.*)");

    std::smatch match;

    if (std::regex_match(endpoint, match, url_regex))
    {
        if (match[1] == "demobus")
        {
            return std::make_unique<backend::req_res::demobus::Connection>(endpoint, conn);
        }
        if (match[1] == "mock")
        {
            return std::make_unique<backend::req_res::mock::Connection>(conn);
        }

        throw std::runtime_error(fmt::format("Unknown transport: {}!", match[1].str()));
    }
    throw std::runtime_error(fmt::format("Cannot parse as URL: {}!", endpoint));
}
} // namespace seanerbus::backend
