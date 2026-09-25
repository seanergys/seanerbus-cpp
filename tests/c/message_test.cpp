// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>

#include <iostream>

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
    seanerbus_error_t* err = NULL;
    REQUIRE(seanerbus_entity_create_from_u64(0, 1, &et, &err) == SEANERBUS_STATUS_OK);

    seanerbus_TimeValueV1_builder_t* bd = NULL;
    REQUIRE(seanerbus_TimeValueV1_builder_create(&bd, &err) == SEANERBUS_STATUS_OK);

    seanerbus_TimeValueV1_set_Time(bd, 1);
    seanerbus_TimeValueV1_set_Value(bd, 1.0);

    seanerbus_message_t* msg;
    REQUIRE(seanerbus_TimeValueV1_builder_to_message(bd, et, &msg, &err) == SEANERBUS_STATUS_OK);

    seanerbus_TimeValueV1_builder_destroy(bd);

    seanerbus_TimeValueV1_reader_t* rd;
    REQUIRE(seanerbus_message_as_TimeValueV1_reader(msg, &rd, &err) == SEANERBUS_STATUS_OK);

    seanerbus_message_destroy(msg);
    REQUIRE(seanerbus_TimeValueV1_get_Time(rd) == 1);
    REQUIRE(seanerbus_TimeValueV1_get_Value(rd) == 1.0);

    seanerbus_TimeValueV1_reader_destroy(rd);
    seanerbus_entity_destroy(et);
}

TEST_CASE("FluxLifecycleEventV2 works")
{
    seanerbus_entity_t* et = nullptr;
    seanerbus_error_t* err = NULL;
    REQUIRE(seanerbus_entity_create_from_u64(0, 1, &et, &err) == SEANERBUS_STATUS_OK);

    seanerbus_FluxLifecycleEventV2_builder_t* bd = NULL;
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

    seanerbus_FluxLifecycleRLiteNode_builder_t* rlite;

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

    seanerbus_FluxError_builder* err_bd;

    REQUIRE(seanerbus_FluxLifecycleEventV2_get_ErrObj_builder(bd, &err_bd, &err) ==
            SEANERBUS_STATUS_OK);

    seanerbus_FluxError_set_Type(err_bd, "aviation");
    seanerbus_FluxError_set_Severity(err_bd, 11);
    seanerbus_FluxError_set_Note(err_bd, "there");
    seanerbus_FluxError_set_UserId(err_bd, 12);
    seanerbus_FluxError_set_WaitStatus(err_bd, 13);

    seanerbus_FluxError_builder_destroy(err_bd);

    seanerbus_message_t* msg;
    REQUIRE(seanerbus_FluxLifecycleEventV2_builder_to_message(bd, et, &msg, &err) ==
            SEANERBUS_STATUS_OK);

    seanerbus_FluxLifecycleEventV2_builder_destroy(bd);

    seanerbus_FluxLifecycleEventV2_reader_t* rd;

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

    seanerbus_FluxLifecycleRLiteNode_reader_t* rlite_rd;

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
    seanerbus_FluxError_reader* err_rd;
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
