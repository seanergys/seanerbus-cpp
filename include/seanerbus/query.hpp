// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <map>
#include <string>
#include <vector>

#include <fmt/format.h>
#include <fmt/ranges.h>

namespace seanerbus
{
class Query
{
public:
    Query() = default;

    Query(const Query&) = default;
    Query(Query&&) = default;
    Query& operator=(const Query&) = default;
    Query& operator=(Query&&) = default;
    ~Query() = default;

    Query(const std::map<std::string, std::string>& query) : query_(query)
    {
    }

    std::string as_string()
    {
        std::vector<std::string> pairs;

        for (const auto& elem : query_)
        {
            pairs.emplace_back(fmt::format("\"{}\" : \"{}\"", elem.first, elem.second));
        }

        return fmt::format("{{ {} }}", fmt::join(pairs, ", "));
    }

    std::map<std::string, std::string> query_pairs() const
    {
        return query_;
    }

    friend bool operator==(const Query& lhs, const Query& rhs)
    {
        return lhs.query_ == rhs.query_;
    }

private:
    std::map<std::string, std::string> query_;
};
} // namespace seanerbus
