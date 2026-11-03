// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/backend/seanerbroker/error_payload.hpp>

#include <capnp/message.h>
#include <capnp/serialize.h>
#include <seanerbus/seanerbroker/seanerbroker.capnp.h>

namespace seanerbus::backend::seanerbroker
{

ErrorPayload ErrorPayload::from_payload(std::vector<std::byte> payload)
{
    capnp::MallocMessageBuilder bld;
    capnp::initMessageBuilderFromFlatArrayCopy(
        kj::ArrayPtr<capnp::word>(reinterpret_cast<capnp::word*>(payload.data()),
                                  payload.size() / sizeof(capnp::word)),
        bld);

    const ::ErrorPayload::Reader rd = bld.getRoot<::ErrorPayload>();

    ErrorPayload err;

    err.kind = rd.getErrorKind();
    err.str = rd.getErrorStr().cStr();

    return err;
}

std::vector<std::byte> ErrorPayload::to_payload() const
{
    capnp::MallocMessageBuilder bld;

    ::ErrorPayload::Builder err = bld.initRoot<::ErrorPayload>();

    err.setErrorKind(kind);
    err.setErrorStr(capnp::Text::Reader(str));

    auto res = capnp::messageToFlatArray(bld);

    return { reinterpret_cast<std::byte*>(res.begin()), reinterpret_cast<std::byte*>(res.end()) };
}
} // namespace seanerbus::backend::seanerbroker
