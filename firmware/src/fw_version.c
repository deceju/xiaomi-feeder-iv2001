/*
 * Firmware version — spec/40-architecture/build-integration.md § Firmware version
 */

#include "fw_version.h"

#include <stdio.h>

const char *fw_version(void)
{
    return FW_VERSION;
}

int fw_version_format_boot_line(char *buf, size_t len, const char *version, boot_bank_t bank)
{
    int written;

    if (buf == NULL || len == 0 || version == NULL) {
        return -1;
    }

    written = snprintf(buf, len, "firmware %s, bank %c", version,
                       (bank == BOOT_BANK_B) ? 'B' : 'A');
    if (written < 0 || (size_t)written >= len) {
        return -1;
    }

    return written;
}
