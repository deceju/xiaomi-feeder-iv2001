/* Tests: spec/40-architecture/build-integration.md § Firmware version,
 *        spec/30-processes/app-logging.md § Boot */

#include <string.h>

#include "unity.h"

#include "fw_version.h"

void test_fw_version_is_a_short_safe_string(void)
{
    const char *v = fw_version();
    size_t i;

    TEST_ASSERT_NOT_NULL(v);
    TEST_ASSERT_GREATER_THAN(0u, strlen(v));
    TEST_ASSERT_LESS_OR_EQUAL(FW_VERSION_MAX_LEN, strlen(v));
    for (i = 0; v[i] != '\0'; i++) {
        char c = v[i];
        TEST_ASSERT_TRUE((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                         (c >= '0' && c <= '9') || c == '.' || c == '_' ||
                         c == '+' || c == '-');
    }
}

void test_fw_version_host_build_reports_dev(void)
{
    /* Host tests never define FW_VERSION_GENERATED. */
    TEST_ASSERT_EQUAL_STRING("dev", fw_version());
}

void test_fw_version_boot_line_bank_a(void)
{
    char buf[64];

    TEST_ASSERT_EQUAL(30, fw_version_format_boot_line(buf, sizeof(buf), "7c03c24-dirty",
                                                      BOOT_BANK_A));
    TEST_ASSERT_EQUAL_STRING("firmware 7c03c24-dirty, bank A", buf);
}

void test_fw_version_boot_line_bank_b(void)
{
    char buf[64];

    TEST_ASSERT_GREATER_THAN(0, fw_version_format_boot_line(buf, sizeof(buf), "v1.0-3-g7c03c24",
                                                            BOOT_BANK_B));
    TEST_ASSERT_EQUAL_STRING("firmware v1.0-3-g7c03c24, bank B", buf);
}

void test_fw_version_boot_line_rejects_short_buffer(void)
{
    char buf[12];

    TEST_ASSERT_EQUAL(-1, fw_version_format_boot_line(buf, sizeof(buf), "7c03c24", BOOT_BANK_A));
}

void test_fw_version_boot_line_rejects_null(void)
{
    char buf[64];

    TEST_ASSERT_EQUAL(-1, fw_version_format_boot_line(buf, sizeof(buf), NULL, BOOT_BANK_A));
    TEST_ASSERT_EQUAL(-1, fw_version_format_boot_line(NULL, sizeof(buf), "dev", BOOT_BANK_A));
}
