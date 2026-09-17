// SPDX-FileCopyrightText: 2026 SEANERGYS Partners <https://seanergys.eu>
//
// SPDX-License-Identifier: MIT

#include <inttypes.h>
#include <seanerbus/c/seanerbus.h>
#include <stdio.h>

int main(void)
{
    seanerbus_entity_t* entity = NULL;
    if (seanerbus_entity_create_from_u64(1, 2, &entity, NULL) != SEANERBUS_STATUS_OK)
    {
        return 1;
    }

    uint64_t upper = 0;
    uint64_t lower = 0;
    const seanerbus_status_t status = seanerbus_entity_get_parts(entity, &upper, &lower, NULL);
    seanerbus_entity_destroy(entity);

    if (status != SEANERBUS_STATUS_OK)
    {
        return 1;
    }

    printf("entity upper=%" PRIu64 ", lower=%" PRIu64 "\n", upper, lower);
    return 0;
}
