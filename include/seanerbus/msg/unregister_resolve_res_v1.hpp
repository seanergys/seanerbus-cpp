// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#pragma once
#include <seanerbus/msg/helpers.hpp>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <cstddef>
#include <cstdint>

#include <capnp/endian.h>
#include <capnp/message.h>
#include <capnp/serialize.h>
#include <seanerbus/msg/msg.capnp.h>

namespace seanerbus::msg
{
/**
 * A "Hello World" Test response
 */
class UnregisterResolveResV1
{
public:
    /**
     * Decode a payload as a UnregisterResolveResV1
     */
    UnregisterResolveResV1(std::pair<uint64_t, std::vector<std::byte>> payload)
    {
        if (payload.first != (uint64_t)::MessageTypes::UNREGISTER_RESOLVE_RES_V1)
        {
            throw std::runtime_error("Trying to decode something as UnregisterResolveResV1 that is "
                                     "not UnregisterResolveResV1");
        }
        capnp::MallocMessageBuilder msg;

        capnp::initMessageBuilderFromFlatArrayCopy(
            kj::ArrayPtr(reinterpret_cast<capnp::word*>(payload.second.data()),
                         payload.second.size() / sizeof(capnp::word)),
            msg);
        ::UnregisterResolveResV1::Reader rd = msg.getRoot<::UnregisterResolveResV1>();

        err_msg = rd.getErrMsg();
        success = rd.getSuccess();
    }

    /**
     * Create a UnregisterResolveResV1 from a string message
     */
    explicit UnregisterResolveResV1(bool success, std::string err_msg)
    : success(success), err_msg(std::move(err_msg))
    {
    }

    /**
     * Serialize the UnregisterResolveResV1 as a Cap'n'Proto payload, which can be sent with the
     * Seanerbus Client API
     */
    std::pair<uint64_t, std::vector<std::byte>> to_capnp() const
    {
        capnp::MallocMessageBuilder msg;

        ::UnregisterResolveResV1::Builder tv_msg = msg.initRoot<::UnregisterResolveResV1>();

        tv_msg.setErrMsg(err_msg);
        tv_msg.setSuccess(success);

        auto res = capnp::messageToFlatArray(msg);

        return to_payload_pair(::MessageTypes::UNREGISTER_RESOLVE_RES_V1, res);
    }

    bool success;
    /**
     * The error message if success is not true.
     */
    std::string err_msg;
};

} // namespace seanerbus::msg
