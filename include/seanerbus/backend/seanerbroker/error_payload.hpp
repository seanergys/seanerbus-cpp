// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <string>
#include <vector>

#include <cstddef>

#include <seanerbus/seanerbroker/seanerbroker.capnp.h>

namespace seanerbus::backend::seanerbroker
{
/**
 * If the SeanerBroker broker runs into an Error (The user tries to request an entity that does not
 * exist)
 *
 * It answers with an ErrorPayload.
 */
struct ErrorPayload
{
    // Decodes the given payload as an ErrorPayload.
    static ErrorPayload from_payload(std::vector<std::byte> payload);
    // Encodes the ErrorPayload object as a payload.
    std::vector<std::byte> to_payload() const;
    // The SeanerBroker ErrorKind of the error.
    ::ErrorPayload::ErrorKind kind;
    // A human readable error description
    std::string str;
};
} // namespace seanerbus::backend::seanerbroker
