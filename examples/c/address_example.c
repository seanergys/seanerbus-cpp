// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <inttypes.h>
#include <seanerbus/c/seanerbus.h>
#include <stdio.h>

int main(void)
{
    seanerbus_address_t* address = NULL;
    if (seanerbus_address_create_from_u64(1, 2, &address, NULL) != SEANERBUS_STATUS_OK)
    {
        return 1;
    }

    uint64_t upper = 0;
    uint64_t lower = 0;
    const seanerbus_status_t status = seanerbus_address_get_parts(address, &upper, &lower, NULL);
    seanerbus_address_destroy(address);

    if (status != SEANERBUS_STATUS_OK)
    {
        return 1;
    }

    printf("address upper=%" PRIu64 ", lower=%" PRIu64 "\n", upper, lower);
    return 0;
}
