// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <inttypes.h>
#include <poll.h>
#include <seanerbus/c/seanerbus.h>
#include <stdio.h>
#include <unistd.h>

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

uint64_t time;
uint64_t value;
seanerbus_entity_t* entity;

static void publish_callback(seanerbus_connection_t* connection, seanerbus_status_t status,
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

    seanerbus_error_t* err;

    seanerbus_TimeValueV1_builder_t* bd;
    if (seanerbus_TimeValueV1_builder_create(&bd, &err) != SEANERBUS_STATUS_OK)
    {
        print_callback_error("subscription", status, error);
        context->failed = 1;
        seanerbus_connection_shutdown(connection, NULL);
        return;
    }

    seanerbus_TimeValueV1_set_Time(bd, time);
    seanerbus_TimeValueV1_set_Value(bd, value);

    time++;
    value++;
    sleep(1);
    seanerbus_message_t* msg;

    if (seanerbus_TimeValueV1_builder_to_message(bd, entity, &msg, &err) != SEANERBUS_STATUS_OK)
    {
        print_callback_error("subscription", status, error);
        context->failed = 1;
        seanerbus_connection_shutdown(connection, NULL);
        return;
    }

    if (seanerbus_connection_publish(connection, msg, publish_callback, user_data, &err) !=
        SEANERBUS_STATUS_OK)
    {
        print_callback_error("publish", status, error);
        context->failed = 1;
        seanerbus_connection_shutdown(connection, NULL);
        return;
    }
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "usage: %s UUID\n", argv[0]);
        return 1;
    }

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

    publish_callback(connection, SEANERBUS_STATUS_OK, NULL, &context);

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
