/* Tests: spec/30-processes/eaten-today.md */

#include "unity.h"

#include "config_keys.h"
#include "eaten_today.h"
#include "fake_config_port.h"

#define DAY1 20261105u
#define DAY2 20261106u

static void setup(void)
{
    fake_config_port_reset();
    eaten_today_test_reset();
    eaten_today_init(DAY1);
}

static void feed_flicker(weight_dg_t dg, unsigned n, uint32_t day);

/* Feed n identical samples. */
static void feed(weight_dg_t dg, unsigned n, uint32_t day)
{
    for (unsigned i = 0u; i < n; i++) {
        eaten_today_on_idle_sample(dg, true, day);
    }
}

void test_eaten_today_starts_at_zero(void)
{
    setup();
    TEST_ASSERT_EQUAL_INT32(0, eaten_today_total_dg());
}

void test_eaten_today_counts_settled_drop(void)
{
    setup();
    feed(500, 8u, DAY1);   /* anchor + settle at 50.0 g */
    feed(420, 8u, DAY1);   /* pet ate 8.0 g */
    TEST_ASSERT_EQUAL_INT32(80, eaten_today_total_dg());
}

void test_eaten_today_ignores_drop_until_settled(void)
{
    setup();
    feed(500, 8u, DAY1);
    feed(420, 2u, DAY1);   /* still moving, not settled */
    TEST_ASSERT_EQUAL_INT32(0, eaten_today_total_dg());
}

void test_eaten_today_ignores_sub_gram_drop(void)
{
    setup();
    feed(500, 8u, DAY1);
    feed(493, 8u, DAY1);
    TEST_ASSERT_EQUAL_INT32(0, eaten_today_total_dg());
}

void test_eaten_today_accumulates_across_meals(void)
{
    setup();
    feed(500, 8u, DAY1);
    feed(450, 8u, DAY1);   /* ate 5 g */
    feed(300, 8u, DAY1);   /* ate 15 g */
    TEST_ASSERT_EQUAL_INT32(200, eaten_today_total_dg());
}

void test_eaten_today_rise_is_never_counted_and_rebases(void)
{
    setup();
    feed(300, 8u, DAY1);
    feed(600, EATEN_TODAY_RISE_CONFIRM_SAMPLES + 8u, DAY1);   /* food added, stays */
    feed(550, 8u, DAY1);   /* ate 5 g from the new level */
    TEST_ASSERT_EQUAL_INT32(50, eaten_today_total_dg());
}

/* Regression: a paw pressing on the bowl rebased the reference upwards, and
 * letting go counted the paw's weight as eaten. */
void test_eaten_today_transient_press_is_not_counted(void)
{
    setup();
    feed(500, 8u, DAY1);
    feed(1000, 8u, DAY1);   /* paw on the bowl for 4 s */
    feed(500, 8u, DAY1);    /* paw lifted */
    TEST_ASSERT_EQUAL_INT32(0, eaten_today_total_dg());
}

void test_eaten_today_press_then_eating_counts_only_food(void)
{
    setup();
    feed(500, 8u, DAY1);
    feed(800, 8u, DAY1);    /* pressing */
    feed(450, 8u, DAY1);    /* ate 5 g */
    TEST_ASSERT_EQUAL_INT32(50, eaten_today_total_dg());
}

void test_eaten_today_top_up_eaten_right_away_counts_from_top_up(void)
{
    setup();
    feed(300, 8u, DAY1);
    feed(600, 8u, DAY1);    /* hand top-up of 30 g */
    feed_flicker(500, EATEN_TODAY_RISE_CONFIRM_SAMPLES, DAY1);   /* eating at once */
    feed(250, 8u, DAY1);    /* bowl settles below the old level */
    TEST_ASSERT_EQUAL_INT32(350, eaten_today_total_dg());
}

void test_eaten_today_invalidate_prevents_counting_dispense_jump(void)
{
    setup();
    feed(500, 8u, DAY1);
    eaten_today_invalidate();
    feed(900, 8u, DAY1);   /* dispense added 40 g: rebased, not eaten */
    feed(900, 8u, DAY1);
    TEST_ASSERT_EQUAL_INT32(0, eaten_today_total_dg());
    feed(850, 8u, DAY1);
    TEST_ASSERT_EQUAL_INT32(50, eaten_today_total_dg());
}

void test_eaten_today_unusable_samples_do_not_count_and_rebase(void)
{
    setup();
    feed(500, 8u, DAY1);
    eaten_today_on_idle_sample(100, false, DAY1);   /* bowl removed */
    feed(900, 8u, DAY1);
    TEST_ASSERT_EQUAL_INT32(0, eaten_today_total_dg());
}

void test_eaten_today_midnight_resets_total(void)
{
    setup();
    feed(500, 8u, DAY1);
    feed(400, 8u, DAY1);
    TEST_ASSERT_EQUAL_INT32(100, eaten_today_total_dg());
    feed(400, 1u, DAY2);
    TEST_ASSERT_EQUAL_INT32(0, eaten_today_total_dg());
    feed(300, 8u, DAY2);
    TEST_ASSERT_EQUAL_INT32(100, eaten_today_total_dg());
}

void test_eaten_today_unknown_clock_keeps_accumulating(void)
{
    setup();
    feed(500, 8u, 0u);
    feed(400, 8u, 0u);
    feed(300, 8u, 0u);
    TEST_ASSERT_EQUAL_INT32(200, eaten_today_total_dg());
}

void test_eaten_today_persists_and_restores_same_day(void)
{
    setup();
    feed(500, 8u, DAY1);
    feed(400, 8u, DAY1);
    eaten_today_flush();   /* reboot */
    eaten_today_test_reset();
    eaten_today_init(DAY1);
    TEST_ASSERT_EQUAL_INT32(100, eaten_today_total_dg());
}

void test_eaten_today_restore_drops_stale_day(void)
{
    setup();
    feed(500, 8u, DAY1);
    feed(400, 8u, DAY1);
    eaten_today_flush();   /* reboot */
    eaten_today_test_reset();
    eaten_today_init(DAY2);
    TEST_ASSERT_EQUAL_INT32(0, eaten_today_total_dg());
}

void test_eaten_today_restore_with_unknown_clock_keeps_total(void)
{
    setup();
    feed(500, 8u, DAY1);
    feed(400, 8u, DAY1);
    eaten_today_flush();   /* reboot */
    eaten_today_test_reset();
    eaten_today_init(0u);
    TEST_ASSERT_EQUAL_INT32(100, eaten_today_total_dg());
}

void test_eaten_today_clock_arrives_after_restore_same_day_keeps_total(void)
{
    setup();
    feed(500, 8u, DAY1);
    feed(400, 8u, DAY1);
    eaten_today_flush();   /* reboot */
    eaten_today_test_reset();
    eaten_today_init(0u);
    feed(400, 2u, DAY1);
    TEST_ASSERT_EQUAL_INT32(100, eaten_today_total_dg());
    feed(400, 2u, DAY2);
    TEST_ASSERT_EQUAL_INT32(0, eaten_today_total_dg());
}

void test_eaten_today_old_schema_total_is_zeroed_once(void)
{
    const config_port_t *cfg = fake_config_port_get();

    fake_config_port_reset();
    TEST_ASSERT_EQUAL(PORT_OK, cfg->write(CONFIG_GROUP_EATEN, CONFIG_KEY_EATEN_DAY, "20261105"));
    TEST_ASSERT_EQUAL(PORT_OK, cfg->write(CONFIG_GROUP_EATEN, CONFIG_KEY_EATEN_DG, "3500"));
    eaten_today_init(20261105u);
    TEST_ASSERT_EQUAL(0, eaten_today_total_dg());
}

void test_eaten_today_reset_zeroes_and_persists(void)
{
    const config_port_t *cfg = fake_config_port_get();
    char buf[16];

    fake_config_port_reset();
    eaten_today_init(20261105u);
    eaten_today_on_idle_sample(500, true, 20261105u);
    eaten_today_reset();
    TEST_ASSERT_EQUAL(0, eaten_today_total_dg());
    TEST_ASSERT_EQUAL(PORT_OK, cfg->read(CONFIG_GROUP_EATEN, CONFIG_KEY_EATEN_DG, buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("0", buf);
}

/* Real CS1270: 1 g resolution, reading flickers by one count (10 dg). */
static void feed_flicker(weight_dg_t dg, unsigned n, uint32_t day)
{
    for (unsigned i = 0u; i < n; i++) {
        eaten_today_on_idle_sample((i % 2u) ? dg + 10 : dg, true, day);
    }
}

void test_eaten_today_counts_meal_on_flickering_scale(void)
{
    setup();
    feed_flicker(300, 12u, DAY1);
    feed_flicker(200, 12u, DAY1);   /* pet ate 10 g */
    TEST_ASSERT_INT32_WITHIN(10, 100, eaten_today_total_dg());
}

void test_eaten_today_flicker_alone_is_never_counted(void)
{
    setup();
    feed_flicker(300, 400u, DAY1);
    TEST_ASSERT_EQUAL_INT32(0, eaten_today_total_dg());
}

void test_eaten_today_small_drops_accumulate_past_threshold(void)
{
    setup();
    feed(500, 8u, DAY1);
    feed(480, 8u, DAY1);   /* 2 g: below the 3 g step, not yet counted */
    TEST_ASSERT_EQUAL_INT32(0, eaten_today_total_dg());
    feed(460, 8u, DAY1);   /* 4 g total since the reference */
    TEST_ASSERT_EQUAL_INT32(40, eaten_today_total_dg());
}

void test_eaten_today_reference_waits_for_settled_level(void)
{
    setup();
    eaten_today_on_idle_sample(880, true, DAY1);   /* bowl still bouncing */
    eaten_today_on_idle_sample(950, true, DAY1);
    feed(900, 8u, DAY1);
    feed(850, 8u, DAY1);
    TEST_ASSERT_EQUAL_INT32(50, eaten_today_total_dg());
}

/* eaten-today.md § Persistence. Regression: every counted step wrote three
 * NVDM keys, without any rate limit. */
void test_eaten_today_counted_steps_are_stored_at_most_every_15_min(void)
{
    const config_port_t *cfg = fake_config_port_get();
    char buf[16];
    unsigned writes;

    setup();
    eaten_today_poll(1000u);            /* boot: starts the 15 min window */
    writes = fake_config_port_write_count();
    feed(500, 8u, DAY1);
    feed(450, 8u, DAY1);
    feed(400, 8u, DAY1);
    feed(350, 8u, DAY1);
    eaten_today_poll(60000u);
    TEST_ASSERT_EQUAL_INT32(150, eaten_today_total_dg());
    TEST_ASSERT_EQUAL_UINT(writes, fake_config_port_write_count());

    eaten_today_poll(1000u + EATEN_TODAY_PERSIST_MS);
    TEST_ASSERT_EQUAL_UINT(writes + 2u, fake_config_port_write_count());   /* day + dg */
    TEST_ASSERT_EQUAL(PORT_OK, cfg->read(CONFIG_GROUP_EATEN, CONFIG_KEY_EATEN_DG, buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("150", buf);

    /* Nothing changed: nothing written. */
    eaten_today_poll(1000u + 3u * EATEN_TODAY_PERSIST_MS);
    TEST_ASSERT_EQUAL_UINT(writes + 2u, fake_config_port_write_count());
}

void test_eaten_today_flush_writes_only_when_dirty(void)
{
    unsigned writes;

    setup();
    writes = fake_config_port_write_count();
    eaten_today_flush();
    TEST_ASSERT_EQUAL_UINT(writes, fake_config_port_write_count());
    feed(500, 8u, DAY1);
    feed(400, 8u, DAY1);
    eaten_today_flush();
    TEST_ASSERT_EQUAL_UINT(writes + 2u, fake_config_port_write_count());
}

void test_eaten_today_failed_store_is_retried(void)
{
    const config_port_t *cfg = fake_config_port_get();
    char buf[16];

    setup();
    eaten_today_poll(0u);
    feed(500, 8u, DAY1);
    feed(400, 8u, DAY1);
    fake_config_port_set_write_fail(true);
    eaten_today_poll(EATEN_TODAY_PERSIST_MS);
    fake_config_port_set_write_fail(false);
    eaten_today_poll(EATEN_TODAY_PERSIST_MS + 1000u);   /* window not over yet */
    TEST_ASSERT_NOT_EQUAL(PORT_OK, cfg->read(CONFIG_GROUP_EATEN, CONFIG_KEY_EATEN_DG, buf, sizeof(buf)));
    eaten_today_poll(2u * EATEN_TODAY_PERSIST_MS);
    TEST_ASSERT_EQUAL(PORT_OK, cfg->read(CONFIG_GROUP_EATEN, CONFIG_KEY_EATEN_DG, buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("100", buf);
}

void test_eaten_today_forget_after_factory_erase_writes_nothing(void)
{
    unsigned writes;

    setup();
    feed(500, 8u, DAY1);
    feed(400, 8u, DAY1);
    eaten_today_forget();
    writes = fake_config_port_write_count();
    eaten_today_flush();
    eaten_today_poll(10u * EATEN_TODAY_PERSIST_MS);
    TEST_ASSERT_EQUAL_UINT(writes, fake_config_port_write_count());
}

void test_eaten_today_version_is_written_at_boot_only(void)
{
    unsigned writes;

    setup();                       /* first boot: ver + day + dg */
    writes = fake_config_port_write_count();
    eaten_today_reset();
    TEST_ASSERT_EQUAL_UINT(writes + 2u, fake_config_port_write_count());
}
