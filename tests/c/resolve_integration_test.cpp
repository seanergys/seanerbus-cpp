// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <seanerbus/client/connection.hpp>
#include <seanerbus/client/simple_event_loop.hpp>
#include <seanerbus/msg/message.hpp>

#include <chrono>
#include <thread>

#include <poll.h>
#include <seanerbus/c/resolve.h>
#include <seanerbus/msg/msg.capnp.h>

namespace
{
constexpr const char* seanerbroker_endpoint = "seanerbroker://localhost:5398";

struct CompletionContext
{
    size_t callback_count = 0;
    seanerbus_status_t status = SEANERBUS_STATUS_UNKNOWN_ERROR;
    bool has_error = false;
};

void register_completion_callback(seanerbus_connection_t* connection, seanerbus_status_t status,
                                  const seanerbus_error_t* error, void* user_data)
{
    auto* context = static_cast<CompletionContext*>(user_data);
    ++context->callback_count;
    context->status = status;
    context->has_error = error != nullptr;
    seanerbus_connection_shutdown(connection, nullptr);
}

void run_c_event_loop(seanerbus_connection_t* connection)
{
    while (true)
    {
        bool is_shutdown = false;
        REQUIRE(seanerbus_connection_is_shutdown(connection, &is_shutdown, nullptr) ==
                SEANERBUS_STATUS_OK);
        if (is_shutdown)
        {
            return;
        }

        int fd = -1;
        REQUIRE(seanerbus_connection_get_fd(connection, &fd, nullptr) == SEANERBUS_STATUS_OK);
        pollfd poll_fd = { fd, POLLIN, 0 };
        REQUIRE(poll(&poll_fd, 1, -1) > 0);
        REQUIRE((poll_fd.revents & POLLIN) != 0);
        REQUIRE(seanerbus_connection_handle(connection, nullptr) == SEANERBUS_STATUS_OK);
    }
}

void run_naming_service()
{
    seanerbus::client::Connection connection(seanerbroker_endpoint, seanerbroker_endpoint);
    connection.register_endpoint(
        seanerbus::msg::Entity::locator(), [](auto& connection, auto result) {
            REQUIRE(result.ok());
            auto request = result.unwrap_ok();
            REQUIRE(request.payload_type() == RegisterResolveReqV1::TYPE);

            seanerbus::msg::MessageBuilder<ErrorResV1> response;
            response.builder().setErrorCode(static_cast<uint64_t>(ErrorCodeV1::OK));
            response.builder().setWhat("");

            connection.respond_to(request, response.to_message(request.entity()),
                                  [](auto& connection, const auto& result) {
                                      REQUIRE(result.ok());
                                      connection.shutdown();
                                  });
        });

    seanerbus::client::SimpleEventLoop event_loop(connection);
    event_loop.run();
    REQUIRE(connection.result().ok());
}
} // namespace

TEST_CASE("C resolve registration invokes its completion callback once")
{
    std::thread naming_service(run_naming_service);
    std::this_thread::sleep_for(std::chrono::seconds(1));

    seanerbus_connection_t* connection = nullptr;
    seanerbus_error_t* error = nullptr;
    CompletionContext completion;
    const seanerbus_name_entry_t name_entries[] = {
        seanerbus_name_entry_from_c_strings("service", "resolve-integration-test"),
    };

    REQUIRE(seanerbus_connection_create(seanerbroker_endpoint, seanerbroker_endpoint, &connection,
                                        &error) == SEANERBUS_STATUS_OK);
    REQUIRE(error == nullptr);

    seanerbus_entity_t* entity = nullptr;
    REQUIRE(seanerbus_entity_create_from_u64(1, 2, &entity, &error) == SEANERBUS_STATUS_OK);
    REQUIRE(error == nullptr);
    REQUIRE(seanerbus_register_resolve(connection, name_entries, 1, entity,
                                       register_completion_callback, &completion,
                                       &error) == SEANERBUS_STATUS_OK);
    REQUIRE(error == nullptr);

    run_c_event_loop(connection);

    REQUIRE(completion.callback_count == 1);
    REQUIRE(completion.status == SEANERBUS_STATUS_OK);
    REQUIRE(!completion.has_error);

    seanerbus_entity_destroy(entity);
    seanerbus_connection_destroy(connection);
    naming_service.join();
}
