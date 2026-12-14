/*
 * Firmware version — spec/40-architecture/build-integration.md § Firmware version
 *
 * The only place FW_VERSION and its "dev" fallback are defined. Firmware
 * builds made by tools/build-firmware.sh get FW_VERSION from the generated
 * fw_version_gen.h; the GCC Makefile defines FW_VERSION_GENERATED only when
 * that header exists. (No __has_include: the SDK toolchain is GCC 4.8.)
 */

#ifndef FW_VERSION_H
#define FW_VERSION_H

#include <stddef.h>

#include "boot_bank.h"

#ifdef FW_VERSION_GENERATED
#include "fw_version_gen.h"
#endif

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

/* Longest version string the build writes (tools/gen-fw-version.sh). */
#define FW_VERSION_MAX_LEN 40u

/* FW_VERSION as a string. */
const char *fw_version(void);

/* "firmware <version>, bank A|B" (app-logging.md § Boot).
 * Returns the length written, or -1 on bad arguments or a short buffer. */
int fw_version_format_boot_line(char *buf, size_t len, const char *version, boot_bank_t bank);

#endif /* FW_VERSION_H */
