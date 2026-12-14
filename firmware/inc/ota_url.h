/*
 * OTA URL validation and MQTT cmd parsing — spec/30-processes/ota-flow.md
 */

#ifndef OTA_URL_H
#define OTA_URL_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "ota_port.h"
#include "port_err.h"
#include "flash_bank_port.h"

port_err_t ota_url_validate(const char *url);

port_err_t ota_cmd_parse(const char *payload,
                         size_t len,
                         char *url_out,
                         size_t url_out_len,
                         uint8_t sha512_out[FLASH_BANK_SHA512_LEN],
                         bool *has_sha512_out);

/*
 * Firmware manifest written by tools/build-firmware.sh next to the bank images
 * (ota-flow.md § One-button install):
 *   {"version":"<git describe>","sha512_a":"<128 hex>","sha512_b":"<128 hex>"}
 * Fills the SHA-512 of petfeeder_<bank_letter>.bin. PORT_ERR_NOT_FOUND when the
 * key is missing, PORT_ERR_INVALID_ARG when it is not 128 hex digits.
 * version_out (optional) gets "version" or "" when absent.
 */
port_err_t ota_manifest_parse(const char *json,
                              size_t len,
                              char bank_letter,
                              uint8_t sha512_out[FLASH_BANK_SHA512_LEN],
                              char *version_out,
                              size_t version_len);

#endif /* OTA_URL_H */
