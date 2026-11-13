// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <inttypes.h>
#include <poll.h>
#include <seanerbus/c/seanerbus.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "seanerbus/c/message.h"

uint64_t timestamp;
uint64_t value;
seanerbus_entity_t* entity;

static void publish_callback(seanerbus_connection_t* connection, seanerbus_status_t status,
                             const seanerbus_error_t* error, void* user_data)
{
    seanerbus_error_t* err;
    seanerbus_TimeValueV1_builder_t* bd;
    if (seanerbus_TimeValueV1_builder_create(&bd, &err) != SEANERBUS_STATUS_OK)
    {
        fprintf(stderr, "Failed to create TimeValueV1: %s\n", seanerbus_error_message(err));
        seanerbus_connection_shutdown(connection, &err);
        return;
    }

    seanerbus_TimeValueV1_set_Time(bd, timestamp);
    seanerbus_TimeValueV1_set_Value(bd, value);
    timestamp++;
    value++;

    sleep(1);
    seanerbus_message_t* msg;
    if (seanerbus_TimeValueV1_builder_to_message(bd, entity, &msg, &err) != SEANERBUS_STATUS_OK)
    {
        fprintf(stderr, "Failed to serialize TimeValueV1: %s\n", seanerbus_error_message(err));
        seanerbus_connection_shutdown(connection, &err);
    }

    printf("Publishing TimeValueV1 pair: %ld, %ld\n", timestamp, value);
    if (seanerbus_connection_publish(connection, msg, publish_callback, NULL, &err) !=
        SEANERBUS_STATUS_OK)
    {
        fprintf(stderr, "Failed to publish first event: %s\n", seanerbus_error_message(err));
        seanerbus_connection_shutdown(connection, &err);
        return;
    }
}

void resolve_callback(seanerbus_connection_t* connection, seanerbus_status_t status,
                      const seanerbus_entity_t* const* entities, size_t entity_count,
                      const seanerbus_error_t* error, void* user_data)
{
    seanerbus_error_t* err;
    if (status != SEANERBUS_STATUS_OK)
    {
        seanerbus_error_clone(error, &err);
        fprintf(stderr, "Failed to resolve name: %s\n", seanerbus_error_message(error));
        seanerbus_connection_shutdown(connection, &err);
        return;
    }

    if (entity_count != 1)
    {
        fprintf(stderr, "Name must resolve to exactly one entity, got %ld instead\n", entity_count);
        seanerbus_error_create("Can not resolve name!", -1, &err);
        seanerbus_connection_shutdown(connection, &err);
        return;
    }

    if (seanerbus_entity_clone(entities[0], &entity, &err) != SEANERBUS_STATUS_OK)
    {
        fprintf(stderr, "Failed to clone resolved entity: %s!\n", seanerbus_error_message(err));
        seanerbus_error_create("Can not resolve name!", -1, &err);
        seanerbus_connection_shutdown(connection, &err);
        return;
    }

    seanerbus_TimeValueV1_builder_t* bd;
    if (seanerbus_TimeValueV1_builder_create(&bd, &err) != SEANERBUS_STATUS_OK)
    {
        fprintf(stderr, "Failed to create TimeValueV1: %s\n", seanerbus_error_message(err));
        seanerbus_error_create("Can not publish first event!", -1, &err);
        seanerbus_connection_shutdown(connection, &err);
        return;
    }

    seanerbus_TimeValueV1_set_Time(bd, timestamp);
    seanerbus_TimeValueV1_set_Value(bd, value);
    timestamp++;
    value++;

    seanerbus_message_t* msg;
    if (seanerbus_TimeValueV1_builder_to_message(bd, entity, &msg, &err) != SEANERBUS_STATUS_OK)
    {
        fprintf(stderr, "Failed to serialize TimeValueV1: %s\n", seanerbus_error_message(err));
        seanerbus_error_create("Can not publish first event!", -1, &err);
        seanerbus_connection_shutdown(connection, &err);
        return;
    }

    printf("Publishing first TimeValueV1 pair: %ld, %ld\n", timestamp, value);
    if (seanerbus_connection_publish(connection, msg, publish_callback, NULL, &err) !=
        SEANERBUS_STATUS_OK)
    {
        fprintf(stderr, "Failed to publish first event: %s\n", seanerbus_error_message(err));
        seanerbus_error_create("Can not publish first event!", -1, &err);
    }
}

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        fprintf(stderr, "usage: %s entity ENTITY\n", argv[0]);
        fprintf(stderr, "or:\n");
        fprintf(stderr, "usage: %s name KEY VALUE [KEY VALUE]...\n", argv[0]);
        return 1;
    }

    seanerbus_connection_t* connection = NULL;
    seanerbus_error_t* error = NULL;

    // Connect to the SeanerBroker
    seanerbus_status_t status = seanerbus_connection_create(
        "seanerbroker://localhost:5398", "seanerbroker://localhost:5398", &connection, &error);
    if (status != SEANERBUS_STATUS_OK)
    {
        seanerbus_entity_destroy(entity);
        fprintf(stderr, "Creating the connection failed: %s\n", seanerbus_error_message(error));
        return 1;
    }

    if (strcmp(argv[1], "entity") == 0)
    {
        // We got an entity directly as an argument
        status = seanerbus_entity_create_from_string(argv[2], &entity, &error);
        if (status != SEANERBUS_STATUS_OK)
        {
            fprintf(stderr, "Parsing %s as entity failed: %s\n", argv[2],
                    seanerbus_error_message(error));
            return 1;
        }

        // Publish the first event
        seanerbus_error_t* err;
        seanerbus_TimeValueV1_builder_t* bd;
        if (seanerbus_TimeValueV1_builder_create(&bd, &err) != SEANERBUS_STATUS_OK)
        {
            fprintf(stderr, "Failed to create TimeValueV1: %s\n", seanerbus_error_message(err));
            return -1;
        }

        seanerbus_TimeValueV1_set_Time(bd, timestamp);
        seanerbus_TimeValueV1_set_Value(bd, value);
        timestamp++;
        value++;

        seanerbus_message_t* msg;
        if (seanerbus_TimeValueV1_builder_to_message(bd, entity, &msg, &err) != SEANERBUS_STATUS_OK)
        {
            fprintf(stderr, "Failed to serialize TimeValueV1: %s\n", seanerbus_error_message(err));
            return -1;
        }

        printf("Publishing first TimeValueV1 pair: %ld, %ld\n", timestamp, value);
        if (seanerbus_connection_publish(connection, msg, publish_callback, NULL, &err) !=
            SEANERBUS_STATUS_OK)
        {
            fprintf(stderr, "Failed to publish first event: %s\n", seanerbus_error_message(err));
            return -1;
        }
    }
    else if (strcmp(argv[1], "name") == 0)
    {
        // We got a name as a result
        if (argc % 2 != 0)
        {
            fprintf(stderr, "'%s name' needs to be given even number of arguments!\n", argv[0]);
            return -1;
        }

        size_t num_name_entries = (argc - 2) / 2;

        printf("Resolving: ");
        for (int i = 0; i < num_name_entries; i++)
        {
            printf("%s=%s ", argv[2 + i * 2], argv[3 + i * 2]);
        }
        printf("\n");

        seanerbus_name_entry_t* entries =
            (seanerbus_name_entry_t*)calloc(num_name_entries, sizeof(seanerbus_name_entry_t));

        for (int i = 0; i < num_name_entries; i++)
        {
            entries[i] = seanerbus_name_entry_from_c_strings(argv[2 + i * 2], argv[3 + i * 2]);
        }

        seanerbus_error_t* err = NULL;
        seanerbus_resolve(connection, entries, num_name_entries, resolve_callback, NULL, &err);
    }
    else
    {
        fprintf(stderr, "Unknown argument: %s, has to be either 'name' or 'entity'!\n", argv[1]);
        return -1;
    }

    int fd = -1;
    status = seanerbus_connection_get_fd(connection, &fd, &error);
    if (status != SEANERBUS_STATUS_OK)
    {
        fprintf(stderr, "Can not get file descriptor of connection: %s\n",
                seanerbus_error_message(error));
        return -1;
    }
    struct pollfd poll_fd = { fd, POLLIN, 0 };
    for (;;)
    {
        if (poll(&poll_fd, 1, -1) < 0)
        {
            perror("poll");
            return 1;
        }

        bool is_shutdown = false;
        status = seanerbus_connection_is_shutdown(connection, &is_shutdown, &error);

        if (status != SEANERBUS_STATUS_OK)
        {
            fprintf(stderr, "Connection was shutdown with an error: %s\n",
                    seanerbus_error_message(error));
            return 1;
        }

        if (is_shutdown)
        {
            break;
        }

        if ((poll_fd.revents & POLLIN) == 1)
        {
            status = seanerbus_connection_handle(connection, &error);
            if (status != SEANERBUS_STATUS_OK)
            {
                fprintf(stderr, "Consuming events from the Connection failed: %s\n",
                        seanerbus_error_message(error));
                return 1;
            }
        }
        if ((poll_fd.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0)
        {
            fprintf(stderr, "Connection fd was closed unexpectedly!\n");
            return 1;
        }
    }

    seanerbus_connection_shutdown(connection, NULL);
    seanerbus_connection_destroy(connection);
    seanerbus_entity_destroy(entity);
    return 0;
}
