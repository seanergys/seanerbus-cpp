// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <inttypes.h>
#include <poll.h>
#include <seanerbus/c/seanerbus.h>
#include <stdio.h>

#include "seanerbus/c/message.h"

static void print_callback_error(const char* operation, seanerbus_status_t status,
                                 const seanerbus_error_t* error)
{
    fprintf(stderr, "%s failed with status %d: %s\n", operation, status,
            seanerbus_error_message(error));
}

static int report_error(const char* operation, seanerbus_status_t status, seanerbus_error_t* error)
{
    print_callback_error(operation, status, error);
    seanerbus_error_destroy(error);
    return 1;
}

struct subscription_context
{
    int failed;
};

static void subscription_callback(seanerbus_connection_t* connection, seanerbus_status_t status,
                                  const seanerbus_message_t* message,
                                  const seanerbus_error_t* error, void* user_data)
{
    struct subscription_context* context = user_data;

    if (status != SEANERBUS_STATUS_OK)
    {
        print_callback_error("subscription", status, error);
        context->failed = 1;
        seanerbus_connection_shutdown(connection, NULL);
        return;
    }

    uint64_t payload_type = 0;
    seanerbus_byte_view_t payload = seanerbus_byte_view_from_data(NULL, 0);
    seanerbus_error_t* accessor_error = NULL;
    const seanerbus_status_t payload_type_status =
        seanerbus_message_get_payload_type(message, &payload_type, &accessor_error);
    if (payload_type_status != SEANERBUS_STATUS_OK)
    {
        report_error("reading payload type", payload_type_status, accessor_error);
        context->failed = 1;
        seanerbus_connection_shutdown(connection, NULL);
        return;
    }
    const seanerbus_status_t payload_status =
        seanerbus_message_get_payload(message, &payload, &accessor_error);
    if (payload_status != SEANERBUS_STATUS_OK)
    {
        report_error("reading payload", payload_status, accessor_error);
        context->failed = 1;
        seanerbus_connection_shutdown(connection, NULL);
        return;
    }

    seanerbus_TimeValueV1_reader_t* rd = NULL;
    seanerbus_error_t* err = NULL;

    if (seanerbus_message_as_TimeValueV1_reader(message, &rd, &err) != SEANERBUS_STATUS_OK)
    {
        report_error("reading payload", payload_status, accessor_error);
        context->failed = 1;
        seanerbus_connection_shutdown(connection, NULL);
        return;
    }
    printf("Received: %lu %f\n", seanerbus_TimeValueV1_get_Time(rd),
           seanerbus_TimeValueV1_get_Value(rd));

    seanerbus_TimeValueV1_reader_destroy(rd);
    printf("received payload type=%" PRIu64 ", size=%zu bytes\n", payload_type, payload.size);
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "usage: %s UUID\n", argv[0]);
        return 1;
    }

    seanerbus_entity_t* entity = NULL;
    seanerbus_connection_t* connection = NULL;
    seanerbus_error_t* error = NULL;
    struct subscription_context context = { 0 };
    int exit_code = 0;

    seanerbus_status_t status = seanerbus_entity_create_from_string(argv[1], &entity, &error);
    if (status != SEANERBUS_STATUS_OK)
    {
        return report_error("creating entity", status, error);
    }

    status = seanerbus_connection_create("seanerbroker://localhost:5398",
                                         "seanerbroker://localhost:5398", &connection, &error);
    if (status != SEANERBUS_STATUS_OK)
    {
        seanerbus_entity_destroy(entity);
        return report_error("creating connection", status, error);
    }

    status =
        seanerbus_connection_subscribe(connection, entity, subscription_callback, &context, &error);
    if (status != SEANERBUS_STATUS_OK)
    {
        seanerbus_connection_destroy(connection);
        seanerbus_entity_destroy(entity);
        return report_error("subscribing", status, error);
    }

    for (;;)
    {
        bool is_shutdown = false;
        status = seanerbus_connection_is_shutdown(connection, &is_shutdown, &error);
        if (status != SEANERBUS_STATUS_OK)
        {
            exit_code = report_error("checking connection", status, error);
            break;
        }
        if (is_shutdown)
        {
            break;
        }

        int fd = -1;
        status = seanerbus_connection_get_fd(connection, &fd, &error);
        if (status != SEANERBUS_STATUS_OK)
        {
            exit_code = report_error("getting connection file descriptor", status, error);
            break;
        }

        struct pollfd poll_fd = { fd, POLLIN, 0 };
        if (poll(&poll_fd, 1, -1) < 0)
        {
            perror("poll");
            exit_code = 1;
            break;
        }
        if ((poll_fd.revents & POLLIN) == 0)
        {
            if ((poll_fd.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0)
            {
                fprintf(stderr, "connection file descriptor became unavailable\n");
                exit_code = 1;
                break;
            }
            continue;
        }

        status = seanerbus_connection_handle(connection, &error);
        if (status != SEANERBUS_STATUS_OK)
        {
            exit_code = report_error("handling connection event", status, error);
            break;
        }
    }

    if (context.failed)
    {
        exit_code = 1;
    }

    seanerbus_connection_shutdown(connection, NULL);
    seanerbus_connection_destroy(connection);
    seanerbus_entity_destroy(entity);
    return exit_code;
}
