// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once

#include <map>
#include <string>
#include <vector>

#include <fmt/format.h>
#include <fmt/ranges.h>

namespace seanerbus
{
class Name
{
public:
    Name() = default;

    Name(const Name&) = default;
    Name(Name&&) = default;
    Name& operator=(const Name&) = default;
    Name& operator=(Name&&) = default;
    ~Name() = default;

    Name(const std::map<std::string, std::string>& name) : name_(name)
    {
    }

    std::string as_string()
    {
        std::vector<std::string> pairs;

        for (const auto& elem : name_)
        {
            pairs.emplace_back(fmt::format("\"{}\" : \"{}\"", elem.first, elem.second));
        }

        return fmt::format("{{ {} }}", fmt::join(pairs, ", "));
    }

    std::map<std::string, std::string> name_pairs() const
    {
        return name_;
    }

    friend bool operator==(const Name& lhs, const Name& rhs)
    {
        return lhs.name_ == rhs.name_;
    }

private:
    std::map<std::string, std::string> name_;
};
} // namespace seanerbus
