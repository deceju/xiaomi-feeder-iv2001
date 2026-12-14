/* Tests: spec/30-processes/uart-console.md (config factory-reset) */

#include "unity.h"

#include "fake_config_port.h"
#include "mqtt_cred.h"
#include "provision_reset.h"
#include "wifi_cred.h"
#include "config_keys.h"
#include "eaten_today.h"

void test_erase_app_groups_succeeds_when_optional_namespaces_missing(void)
{
    fake_config_port_reset();
    wifi_cred_save(fake_config_port_get(), "HomeNet", "password1");
    mqtt_cred_save_host(fake_config_port_get(), "broker.local");

    TEST_ASSERT_TRUE(provision_erase_app_groups(fake_config_port_get()));
    TEST_ASSERT_FALSE(wifi_cred_is_stored(fake_config_port_get()));
    TEST_ASSERT_FALSE(mqtt_cred_is_stored(fake_config_port_get()));
}

void test_erase_app_groups_fails_on_io_error(void)
{
    (void)0;
    TEST_IGNORE_MESSAGE("no injectable IO fault in fake_config_port yet");
}

/* eaten-today.md § Persistence: the erase sticks; the reboot flush that
 * follows a factory reset must not write the eaten group back. */
void test_erase_app_groups_keeps_eaten_erased_through_flush(void)
{
    const config_port_t *cfg = fake_config_port_get();
    char buf[16];

    fake_config_port_reset();
    eaten_today_init(20261105u);
    for (unsigned i = 0u; i < 8u; i++) {
        eaten_today_on_idle_sample(500, true, 20261105u);
    }
    for (unsigned i = 0u; i < 8u; i++) {
        eaten_today_on_idle_sample(400, true, 20261105u);
    }
    TEST_ASSERT_TRUE(provision_erase_app_groups(cfg));
    eaten_today_flush();
    TEST_ASSERT_NOT_EQUAL(PORT_OK, cfg->read(CONFIG_GROUP_EATEN, CONFIG_KEY_EATEN_DG, buf, sizeof(buf)));
    TEST_ASSERT_NOT_EQUAL(PORT_OK, cfg->read(CONFIG_GROUP_EATEN, CONFIG_KEY_EATEN_DAY, buf, sizeof(buf)));
    eaten_today_test_reset();
}
