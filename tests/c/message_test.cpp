// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <cstring>

#include <seanerbus/c/message.h>
#include <seanerbus/c/types.h>

#include "seanerbus/c/status.h"

// Catch2's expression decomposition intentionally resembles a chained comparison.
// NOLINTBEGIN(bugprone-chained-comparison)
TEST_CASE("C message API creates, copies, and inspects messages")
{
    char payload_type_buffer[sizeof("TimeValueV1")] = { 0 };
    char short_buffer[sizeof("TimeValueV1") - 1];
    char user_type_buffer[64] = { 0 };
    char unknown_type_buffer[64] = { 0 };
    unsigned char payload_data[] = { 1, 2, 3 };
    std::uint64_t matching_id = 0;
    std::uint64_t payload_type = 0;
    std::uint64_t upper = 0;
    std::uint64_t lower = 0;
    size_t string_size = 0;
    bool is_user_defined = false;
    seanerbus_entity_t* entity = nullptr;
    seanerbus_entity_t* message_entity = nullptr;
    seanerbus_message_t* message = nullptr;
    seanerbus_message_t* clone = nullptr;
    seanerbus_message_t* empty_message = nullptr;
    seanerbus_message_t* user_message = nullptr;
    seanerbus_message_t* unknown_message = nullptr;
    seanerbus_byte_view_t payload =
        seanerbus_byte_view_from_data(payload_data, sizeof(payload_data));
    seanerbus_byte_view_t payload_view = seanerbus_byte_view_from_data(nullptr, 0);

    REQUIRE(seanerbus_entity_create_from_u64(10, 20, &entity, nullptr) == SEANERBUS_STATUS_OK);

    REQUIRE(seanerbus_message_create(nullptr, SEANERBUS_PAYLOAD_TIME_VALUE_V1, payload, 42,
                                     &message, nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_create(entity, SEANERBUS_PAYLOAD_TIME_VALUE_V1, payload, 42, nullptr,
                                     nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    payload = seanerbus_byte_view_from_data(nullptr, sizeof(payload_data));
    REQUIRE(seanerbus_message_create(entity, SEANERBUS_PAYLOAD_TIME_VALUE_V1, payload, 42, &message,
                                     nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    payload = seanerbus_byte_view_from_data(payload_data, sizeof(payload_data));

    REQUIRE(seanerbus_message_create(entity, SEANERBUS_PAYLOAD_TIME_VALUE_V1, payload, 42, &message,
                                     nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(message != nullptr);

    REQUIRE(seanerbus_message_get_matching_id(nullptr, &matching_id, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_matching_id(message, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_matching_id(message, &matching_id, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(matching_id == 42);

    REQUIRE(seanerbus_message_get_entity(nullptr, &message_entity, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_entity(message, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_entity(message, &message_entity, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_entity_get_parts(message_entity, &upper, &lower, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(upper == 10);
    REQUIRE(lower == 20);

    REQUIRE(seanerbus_message_is_user_defined_payload(nullptr, &is_user_defined, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_is_user_defined_payload(message, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_is_user_defined_payload(message, &is_user_defined, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(!is_user_defined);

    REQUIRE(seanerbus_message_get_payload_type(nullptr, &payload_type, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_payload_type(message, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_payload_type(message, &payload_type, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(payload_type == SEANERBUS_PAYLOAD_TIME_VALUE_V1);

    REQUIRE(seanerbus_message_get_payload_type_as_string(
                nullptr, nullptr, 0, &string_size, nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_payload_type_as_string(message, nullptr, 0, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_payload_type_as_string(message, nullptr, 0, &string_size,
                                                         nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(string_size == sizeof(payload_type_buffer));
    memset(short_buffer, 'x', sizeof(short_buffer));
    REQUIRE(seanerbus_message_get_payload_type_as_string(message, short_buffer,
                                                         sizeof(short_buffer), &string_size,
                                                         nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(short_buffer[0] == 'x');
    REQUIRE(seanerbus_message_get_payload_type_as_string(message, payload_type_buffer,
                                                         sizeof(payload_type_buffer), &string_size,
                                                         nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(std::strcmp(payload_type_buffer, "TimeValueV1") == 0);

    REQUIRE(seanerbus_message_get_payload(nullptr, &payload_view, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_payload(message, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_get_payload(message, &payload_view, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(payload_view.size == sizeof(payload_data));
    REQUIRE(std::memcmp(payload_view.data, payload_data, sizeof(payload_data)) == 0);
    payload_data[0] = 99;
    REQUIRE(std::memcmp(payload_view.data, "\x01\x02\x03", payload_view.size) == 0);

    REQUIRE(seanerbus_message_clone(nullptr, &clone, nullptr) == SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_clone(message, nullptr, nullptr) ==
            SEANERBUS_STATUS_INVALID_ARGUMENT);
    REQUIRE(seanerbus_message_clone(message, &clone, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(clone != nullptr);
    REQUIRE(clone != message);
    REQUIRE(seanerbus_message_get_payload(clone, &payload_view, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(std::memcmp(payload_view.data, "\x01\x02\x03", payload_view.size) == 0);

    payload = seanerbus_byte_view_from_data(nullptr, 0);
    REQUIRE(seanerbus_message_create(entity, SEANERBUS_PAYLOAD_FLUX_LIFECYCLE_HEARTBEAT_V1, payload,
                                     0, &empty_message, nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_message_get_payload(empty_message, &payload_view, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(payload_view.size == 0);

    REQUIRE(seanerbus_message_create(entity, UINT64_C(1) << 63, payload, 1, &user_message,
                                     nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_message_is_user_defined_payload(user_message, &is_user_defined, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(is_user_defined);
    REQUIRE(seanerbus_message_get_payload_type_as_string(user_message, user_type_buffer,
                                                         sizeof(user_type_buffer), &string_size,
                                                         nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(std::strcmp(user_type_buffer, "user-defined payload (9223372036854775808)") == 0);

    REQUIRE(seanerbus_message_create(entity, 1234, payload, 1, &unknown_message, nullptr) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_message_get_payload_type_as_string(unknown_message, unknown_type_buffer,
                                                         sizeof(unknown_type_buffer), &string_size,
                                                         nullptr) == SEANERBUS_STATUS_OK);
    REQUIRE(std::strcmp(unknown_type_buffer, "Unknown payload type (1234)") == 0);

    seanerbus_message_destroy(nullptr);
    seanerbus_message_destroy(unknown_message);
    seanerbus_message_destroy(user_message);
    seanerbus_message_destroy(empty_message);
    seanerbus_message_destroy(clone);
    seanerbus_message_destroy(message);
    seanerbus_entity_destroy(message_entity);
    seanerbus_entity_destroy(entity);
}

TEST_CASE("TimeValueV1 works")
{
    seanerbus_entity_t* et = nullptr;
    seanerbus_error_t* err = nullptr;
    REQUIRE(seanerbus_entity_create_from_u64(0, 1, &et, &err) == SEANERBUS_STATUS_OK);

    seanerbus_TimeValueV1_builder_t* bd = nullptr;
    REQUIRE(seanerbus_TimeValueV1_builder_create(&bd, &err) == SEANERBUS_STATUS_OK);

    seanerbus_TimeValueV1_set_Time(bd, 1);
    seanerbus_TimeValueV1_set_Value(bd, 1.0);

    seanerbus_message_t* msg = nullptr;
    REQUIRE(seanerbus_TimeValueV1_builder_to_message(bd, et, &msg, &err) == SEANERBUS_STATUS_OK);

    seanerbus_TimeValueV1_builder_destroy(bd);

    seanerbus_TimeValueV1_reader_t* rd = nullptr;
    REQUIRE(seanerbus_message_as_TimeValueV1_reader(msg, &rd, &err) == SEANERBUS_STATUS_OK);

    seanerbus_message_destroy(msg);
    REQUIRE(seanerbus_TimeValueV1_get_Time(rd) == 1);
    REQUIRE(seanerbus_TimeValueV1_get_Value(rd) == 1.0);

    seanerbus_TimeValueV1_reader_destroy(rd);
    seanerbus_entity_destroy(et);
}

TEST_CASE("GetReqV1 serializes a fieldless request for an entity")
{
    seanerbus_entity_t* entity = nullptr;
    seanerbus_entity_t* message_entity = nullptr;
    seanerbus_error_t* error = nullptr;
    seanerbus_GetReqV1_builder_t* builder = nullptr;
    seanerbus_GetReqV1_reader_t* reader = nullptr;
    seanerbus_message_t* message = nullptr;
    std::uint64_t payload_type = 0;
    std::uint64_t upper = 0;
    std::uint64_t lower = 0;
    seanerbus_byte_view_t payload = seanerbus_byte_view_from_data(nullptr, 0);

    REQUIRE(seanerbus_entity_create_from_u64(10, 20, &entity, &error) == SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_GetReqV1_builder_create(&builder, &error) == SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_GetReqV1_builder_to_message(builder, entity, &message, &error) ==
            SEANERBUS_STATUS_OK);
    seanerbus_GetReqV1_builder_destroy(builder);

    REQUIRE(seanerbus_message_get_payload_type(message, &payload_type, &error) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(payload_type == SEANERBUS_PAYLOAD_GET_REQ_V1);
    REQUIRE(seanerbus_message_get_entity(message, &message_entity, &error) == SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_entity_get_parts(message_entity, &upper, &lower, &error) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(upper == 10);
    REQUIRE(lower == 20);
    REQUIRE(seanerbus_message_get_payload(message, &payload, &error) == SEANERBUS_STATUS_OK);
    REQUIRE(payload.size > 0);
    REQUIRE(seanerbus_message_as_GetReqV1_reader(message, &reader, &error) == SEANERBUS_STATUS_OK);

    seanerbus_message_destroy(message);
    seanerbus_GetReqV1_reader_destroy(reader);
    seanerbus_entity_destroy(message_entity);
    seanerbus_entity_destroy(entity);
    seanerbus_error_destroy(error);
}

TEST_CASE("GetResV1 preserves a 64-bit reading and its timestamp")
{
    std::uint64_t time = 0;
    SECTION("Unknown reading time")
    {
        time = 0;
    }
    SECTION("Known reading time above 32 bits")
    {
        time = UINT64_C(0x123456789abcdef0);
    }

    seanerbus_entity_t* entity = nullptr;
    seanerbus_error_t* error = nullptr;
    seanerbus_GetResV1_builder_t* builder = nullptr;
    seanerbus_GetResV1_reader_t* reader = nullptr;
    seanerbus_message_t* message = nullptr;
    std::uint64_t payload_type = 0;

    REQUIRE(seanerbus_entity_create_from_u64(10, 20, &entity, &error) == SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_GetResV1_builder_create(&builder, &error) == SEANERBUS_STATUS_OK);
    seanerbus_GetResV1_set_Value(builder, UINT64_MAX);
    seanerbus_GetResV1_set_Time(builder, time);
    REQUIRE(seanerbus_GetResV1_builder_to_message(builder, entity, &message, &error) ==
            SEANERBUS_STATUS_OK);
    seanerbus_GetResV1_builder_destroy(builder);

    REQUIRE(seanerbus_message_get_payload_type(message, &payload_type, &error) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(payload_type == SEANERBUS_PAYLOAD_GET_RES_V1);
    REQUIRE(seanerbus_message_as_GetResV1_reader(message, &reader, &error) == SEANERBUS_STATUS_OK);
    seanerbus_message_destroy(message);

    REQUIRE(seanerbus_GetResV1_get_Value(reader) == UINT64_MAX);
    REQUIRE(seanerbus_GetResV1_get_Time(reader) == time);

    seanerbus_GetResV1_reader_destroy(reader);
    seanerbus_entity_destroy(entity);
    seanerbus_error_destroy(error);
}

TEST_CASE("SetReqV1 preserves zero and the maximum unsigned 64-bit value")
{
    std::uint64_t value = 0;
    SECTION("Zero value")
    {
        value = 0;
    }
    SECTION("Maximum unsigned 64-bit value")
    {
        value = UINT64_MAX;
    }

    seanerbus_entity_t* entity = nullptr;
    seanerbus_error_t* error = nullptr;
    seanerbus_SetReqV1_builder_t* builder = nullptr;
    seanerbus_SetReqV1_reader_t* reader = nullptr;
    seanerbus_message_t* message = nullptr;
    std::uint64_t payload_type = 0;

    REQUIRE(seanerbus_entity_create_from_u64(10, 20, &entity, &error) == SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_SetReqV1_builder_create(&builder, &error) == SEANERBUS_STATUS_OK);
    seanerbus_SetReqV1_set_Value(builder, value);
    REQUIRE(seanerbus_SetReqV1_builder_to_message(builder, entity, &message, &error) ==
            SEANERBUS_STATUS_OK);
    seanerbus_SetReqV1_builder_destroy(builder);

    REQUIRE(seanerbus_message_get_payload_type(message, &payload_type, &error) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(payload_type == SEANERBUS_PAYLOAD_SET_REQ_V1);
    REQUIRE(seanerbus_message_as_SetReqV1_reader(message, &reader, &error) == SEANERBUS_STATUS_OK);
    seanerbus_message_destroy(message);

    REQUIRE(seanerbus_SetReqV1_get_Value(reader) == value);

    seanerbus_SetReqV1_reader_destroy(reader);
    seanerbus_entity_destroy(entity);
    seanerbus_error_destroy(error);
}

TEST_CASE("ErrorResV1 preserves result codes and optional descriptions")
{
    seanerbus_entity_t* entity = nullptr;
    seanerbus_error_t* error = nullptr;
    seanerbus_ErrorResV1_builder_t* builder = nullptr;
    seanerbus_ErrorResV1_reader_t* reader = nullptr;
    seanerbus_message_t* message = nullptr;
    std::uint64_t payload_type = 0;
    std::uint64_t error_code = 0;
    const char* description = "";
    bool has_description = false;

    REQUIRE(seanerbus_entity_create_from_u64(10, 20, &entity, &error) == SEANERBUS_STATUS_OK);
    REQUIRE(seanerbus_ErrorResV1_builder_create(&builder, &error) == SEANERBUS_STATUS_OK);

    SECTION("Success without a description")
    {
        error_code = 0;
    }
    SECTION("Wrong schema with a copied description")
    {
        error_code = 1;
        description = "Wrong schema";
        has_description = true;
        char text[] = "Wrong schema";
        seanerbus_ErrorResV1_set_What(builder, text);
        text[0] = 'X';
    }
    SECTION("Use-case-specific error with an explicitly empty description")
    {
        error_code = UINT64_C(0x8000000000000001);
        has_description = true;
        seanerbus_ErrorResV1_set_What(builder, "");
    }

    seanerbus_ErrorResV1_set_ErrorCode(builder, error_code);
    REQUIRE(seanerbus_ErrorResV1_builder_to_message(builder, entity, &message, &error) ==
            SEANERBUS_STATUS_OK);
    seanerbus_ErrorResV1_builder_destroy(builder);

    REQUIRE(seanerbus_message_get_payload_type(message, &payload_type, &error) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(payload_type == SEANERBUS_PAYLOAD_ERROR_RES_V1);
    REQUIRE(seanerbus_message_as_ErrorResV1_reader(message, &reader, &error) ==
            SEANERBUS_STATUS_OK);
    seanerbus_message_destroy(message);

    REQUIRE(seanerbus_ErrorResV1_get_ErrorCode(reader) == error_code);
    REQUIRE(seanerbus_ErrorResV1_has_What(reader) == has_description);
    REQUIRE(std::strcmp(seanerbus_ErrorResV1_get_What(reader), description) == 0);

    seanerbus_ErrorResV1_reader_destroy(reader);
    seanerbus_entity_destroy(entity);
    seanerbus_error_destroy(error);
}

TEST_CASE("FluxLifecycleEventV2 works")
{
    seanerbus_entity_t* et = nullptr;
    seanerbus_error_t* err = nullptr;
    REQUIRE(seanerbus_entity_create_from_u64(0, 1, &et, &err) == SEANERBUS_STATUS_OK);

    seanerbus_FluxLifecycleEventV2_builder_t* bd = nullptr;
    REQUIRE(seanerbus_FluxLifecycleEventV2_builder_create(&bd, &err) == SEANERBUS_STATUS_OK);

    seanerbus_FluxLifecycleEventV2_set_Jobid(bd, 1);
    seanerbus_FluxLifecycleEventV2_set_JobidF58(bd, "hello world");
    seanerbus_FluxLifecycleEventV2_set_State(bd, FLUX_LIFECYCLE_STATE_CLEANUP);
    seanerbus_FluxLifecycleEventV2_set_PrevState(bd, FLUX_LIFECYCLE_STATE_NEW);
    seanerbus_FluxLifecycleEventV2_set_NNodes(bd, 2);
    seanerbus_FluxLifecycleEventV2_set_NGpus(bd, 3);
    seanerbus_FluxLifecycleEventV2_set_NCpus(bd, 4);
    seanerbus_FluxLifecycleEventV2_set_Owner(bd, 5);
    seanerbus_FluxLifecycleEventV2_set_OwnerName(bd, "jeff");
    seanerbus_FluxLifecycleEventV2_set_JobName(bd, "myjob");
    seanerbus_FluxLifecycleEventV2_set_JobDisplayName(bd, "mydisplayjob");
    seanerbus_FluxLifecycleEventV2_set_Budget(bd, "3.50");
    seanerbus_FluxLifecycleEventV2_set_Queue(bd, "poolcue");
    seanerbus_FluxLifecycleEventV2_set_SubmitTime(bd, 6);
    seanerbus_FluxLifecycleEventV2_set_RequestedWalltime(bd, 7);
    seanerbus_FluxLifecycleEventV2_set_Priority(bd, 8);
    seanerbus_FluxLifecycleEventV2_init_NodeList(bd, 3);
    seanerbus_FluxLifecycleEventV2_set_NodeList(bd, 0, "foo");
    seanerbus_FluxLifecycleEventV2_set_NodeList(bd, 1, "bar");
    seanerbus_FluxLifecycleEventV2_set_NodeList(bd, 2, "baz");

    REQUIRE(seanerbus_FluxLifecycleEventV2_init_RLite(bd, 2, &err) == SEANERBUS_STATUS_OK);

    seanerbus_FluxLifecycleRLiteNode_builder_t* rlite = nullptr;

    REQUIRE(seanerbus_FluxLifecycleEventV2_get_RLite_builder(bd, 0, &rlite, &err) ==
            SEANERBUS_STATUS_OK);
    seanerbus_FluxLifecycleRLiteNode_set_Ranks(rlite, "According");
    seanerbus_FluxLifecycleRLiteNode_set_ChildCores(rlite, "to");
    seanerbus_FluxLifecycleRLiteNode_set_ChildGpus(rlite, "all");
    seanerbus_FluxLifecycleRLiteNode_builder_destroy(rlite);

    REQUIRE(seanerbus_FluxLifecycleEventV2_get_RLite_builder(bd, 1, &rlite, &err) ==
            SEANERBUS_STATUS_OK);

    seanerbus_FluxLifecycleRLiteNode_set_Ranks(rlite, "known");
    seanerbus_FluxLifecycleRLiteNode_set_ChildCores(rlite, "laws");
    seanerbus_FluxLifecycleRLiteNode_set_ChildGpus(rlite, "of");

    seanerbus_FluxLifecycleRLiteNode_builder_destroy(rlite);

    seanerbus_FluxLifecycleEventV2_set_StartTime(bd, 9);
    seanerbus_FluxLifecycleEventV2_set_RcState(bd, FLUX_FINISH_STATE_CANCELLED);
    seanerbus_FluxLifecycleEventV2_set_FinishTime(bd, 10);

    seanerbus_FluxError_builder* err_bd = nullptr;

    REQUIRE(seanerbus_FluxLifecycleEventV2_get_ErrObj_builder(bd, &err_bd, &err) ==
            SEANERBUS_STATUS_OK);

    seanerbus_FluxError_set_Type(err_bd, "aviation");
    seanerbus_FluxError_set_Severity(err_bd, 11);
    seanerbus_FluxError_set_Note(err_bd, "there");
    seanerbus_FluxError_set_UserId(err_bd, 12);
    seanerbus_FluxError_set_WaitStatus(err_bd, 13);

    seanerbus_FluxError_builder_destroy(err_bd);

    seanerbus_message_t* msg = nullptr;
    REQUIRE(seanerbus_FluxLifecycleEventV2_builder_to_message(bd, et, &msg, &err) ==
            SEANERBUS_STATUS_OK);

    seanerbus_FluxLifecycleEventV2_builder_destroy(bd);

    seanerbus_FluxLifecycleEventV2_reader_t* rd = nullptr;

    REQUIRE(seanerbus_message_as_FluxLifecycleEventV2_reader(msg, &rd, &err) ==
            SEANERBUS_STATUS_OK);

    seanerbus_message_destroy(msg);

    REQUIRE(seanerbus_FluxLifecycleEventV2_get_Jobid(rd) == 1);
    REQUIRE(strcmp(seanerbus_FluxLifecycleEventV2_get_JobidF58(rd), "hello world") == 0);
    REQUIRE(seanerbus_FluxLifecycleEventV2_has_JobidF58(rd));
    REQUIRE(seanerbus_FluxLifecycleEventV2_get_State(rd) == FLUX_LIFECYCLE_STATE_CLEANUP);
    REQUIRE(seanerbus_FluxLifecycleEventV2_get_PrevState(rd) == FLUX_LIFECYCLE_STATE_NEW);
    REQUIRE(seanerbus_FluxLifecycleEventV2_get_NNodes(rd) == 2);
    REQUIRE(seanerbus_FluxLifecycleEventV2_get_NGpus(rd) == 3);
    REQUIRE(seanerbus_FluxLifecycleEventV2_get_NCpus(rd) == 4);
    REQUIRE(seanerbus_FluxLifecycleEventV2_get_Owner(rd) == 5);
    REQUIRE(strcmp(seanerbus_FluxLifecycleEventV2_get_OwnerName(rd), "jeff") == 0);
    REQUIRE(strcmp(seanerbus_FluxLifecycleEventV2_get_JobName(rd), "myjob") == 0);
    REQUIRE(strcmp(seanerbus_FluxLifecycleEventV2_get_JobDisplayName(rd), "mydisplayjob") == 0);
    REQUIRE(strcmp(seanerbus_FluxLifecycleEventV2_get_Budget(rd), "3.50") == 0);
    REQUIRE(strcmp(seanerbus_FluxLifecycleEventV2_get_Queue(rd), "poolcue") == 0);
    REQUIRE(seanerbus_FluxLifecycleEventV2_get_SubmitTime(rd) == 6);
    REQUIRE(seanerbus_FluxLifecycleEventV2_get_RequestedWalltime(rd) == 7);
    REQUIRE(seanerbus_FluxLifecycleEventV2_get_Priority(rd) == 8);

    REQUIRE(seanerbus_FluxLifecycleEventV2_has_NodeList(rd));
    REQUIRE(seanerbus_FluxLifecycleEventV2_NodeList_size(rd) == 3);
    REQUIRE(strcmp(seanerbus_FluxLifecycleEventV2_get_NodeList(rd, 0), "foo") == 0);
    REQUIRE(strcmp(seanerbus_FluxLifecycleEventV2_get_NodeList(rd, 1), "bar") == 0);
    REQUIRE(strcmp(seanerbus_FluxLifecycleEventV2_get_NodeList(rd, 2), "baz") == 0);

    REQUIRE(seanerbus_FluxLifecycleEventV2_has_RLite(rd));
    REQUIRE(seanerbus_FluxLifecycleEventV2_RLite_size(rd) == 2);

    seanerbus_FluxLifecycleRLiteNode_reader_t* rlite_rd = nullptr;

    REQUIRE(seanerbus_FluxLifecycleEventV2_get_RLite(rd, 0, &rlite_rd, &err) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(strcmp(seanerbus_FluxLifecycleRLiteNode_get_Ranks(rlite_rd), "According") == 0);
    REQUIRE(strcmp(seanerbus_FluxLifecycleRLiteNode_get_ChildCores(rlite_rd), "to") == 0);
    REQUIRE(strcmp(seanerbus_FluxLifecycleRLiteNode_get_ChildGpus(rlite_rd), "all") == 0);

    seanerbus_FluxLifecycleRLiteNode_reader_destroy(rlite_rd);

    REQUIRE(seanerbus_FluxLifecycleEventV2_get_RLite(rd, 1, &rlite_rd, &err) ==
            SEANERBUS_STATUS_OK);
    REQUIRE(strcmp(seanerbus_FluxLifecycleRLiteNode_get_Ranks(rlite_rd), "known") == 0);
    REQUIRE(strcmp(seanerbus_FluxLifecycleRLiteNode_get_ChildCores(rlite_rd), "laws") == 0);
    REQUIRE(strcmp(seanerbus_FluxLifecycleRLiteNode_get_ChildGpus(rlite_rd), "of") == 0);

    seanerbus_FluxLifecycleRLiteNode_reader_destroy(rlite_rd);

    REQUIRE(seanerbus_FluxLifecycleEventV2_get_StartTime(rd) == 9);
    REQUIRE(seanerbus_FluxLifecycleEventV2_get_RcState(rd) == FLUX_FINISH_STATE_CANCELLED);
    REQUIRE(seanerbus_FluxLifecycleEventV2_get_FinishTime(rd) == 10);

    REQUIRE(seanerbus_FluxLifecycleEventV2_has_ErrObj(rd));
    seanerbus_FluxError_reader* err_rd = nullptr;
    REQUIRE(seanerbus_FluxLifecycleEventV2_get_ErrObj(rd, &err_rd, &err) == SEANERBUS_STATUS_OK);

    REQUIRE(strcmp(seanerbus_FluxError_get_Type(err_rd), "aviation") == 0);
    REQUIRE(seanerbus_FluxError_get_Severity(err_rd) == 11);
    REQUIRE(strcmp(seanerbus_FluxError_get_Note(err_rd), "there") == 0);
    REQUIRE(seanerbus_FluxError_get_UserId(err_rd) == 12);
    REQUIRE(seanerbus_FluxError_get_WaitStatus(err_rd) == 13);

    seanerbus_FluxError_reader_destroy(err_rd);

    seanerbus_FluxLifecycleEventV2_reader_destroy(rd);

    seanerbus_entity_destroy(et);
}

// NOLINTEND(bugprone-chained-comparison)
