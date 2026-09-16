// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <seanerbus/c/connection.h>
#include <seanerbus/c/export.h>
#include <seanerbus/c/message.h>
#include <seanerbus/c/resolve.h>
#include <seanerbus/c/seanerbus.h>
#include <seanerbus/c/status.h>
#include <seanerbus/c/time_series.h>
#include <seanerbus/c/types.h>

int main(void)
{
    seanerbus_status_t status = SEANERBUS_STATUS_OK;
    seanerbus_address_t* address = 0;
    seanerbus_connection_t* connection = 0;
    seanerbus_message_t* message = 0;
    seanerbus_name_entry_t* name_entry = 0;
    seanerbus_byte_view_t payload = { 0, 0 };
    seanerbus_string_view_t text = { 0, 0 };
    (void)status;
    (void)address;
    (void)connection;
    (void)message;
    (void)name_entry;
    (void)payload;
    (void)text;
    return 0;
}
