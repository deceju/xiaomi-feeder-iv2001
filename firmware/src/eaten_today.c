/*
 * Eaten-today tracking — spec/30-processes/eaten-today.md
 */

#include "eaten_today.h"

#include <stdio.h>
#include <stdlib.h>

#include "app_log.h"
#include "config_keys.h"
#include "config_port.h"
#include "time_local.h"

static weight_dg_t s_total_dg;
static uint32_t s_day;
static weight_dg_t s_ref_dg;
static bool s_ref_valid;
static weight_dg_t s_win[EATEN_TODAY_SETTLE_SAMPLES];
static unsigned s_win_len;
static unsigned s_win_head;
static bool s_rise;             /* rise pending (eaten-today.md rule 5) */
static weight_dg_t s_rise_dg;
static unsigned s_rise_samples;
static bool s_dirty;            /* RAM total differs from the NVDM copy */
static bool s_forgotten;        /* group erased (factory reset): never write again */
static bool s_window_started;
static uint32_t s_last_store_ms;

static bool eaten_today_write_u32(const config_port_t *cfg, const char *key, uint32_t v)
{
    char buf[16];
    int n = snprintf(buf, sizeof(buf), "%lu", (unsigned long)v);

    if (n <= 0 || (size_t)n >= sizeof(buf) || cfg->write(CONFIG_GROUP_EATEN, key, buf) != PORT_OK) {
        app_log_warn("eaten", "store failed (%s)", key);
        return false;
    }
    return true;
}

/* eaten-today.md § Persistence: day then dg; dirty stays set on failure. */
static void eaten_today_persist(void)
{
    const config_port_t *cfg = config_port_get();

    if (s_forgotten) {
        return;
    }
    s_dirty = true;
    if (cfg == NULL) {
        return;
    }
    if (eaten_today_write_u32(cfg, CONFIG_KEY_EATEN_DAY, s_day) &&
        eaten_today_write_u32(cfg, CONFIG_KEY_EATEN_DG, (uint32_t)s_total_dg)) {
        s_dirty = false;
    }
}

static void eaten_today_store_version(void)
{
    const config_port_t *cfg = config_port_get();

    if (cfg != NULL) {
        (void)eaten_today_write_u32(cfg, CONFIG_KEY_EATEN_VER, EATEN_TODAY_SCHEMA_VERSION);
    }
}

void eaten_today_poll(uint32_t now_ms)
{
    if (!s_window_started) {
        s_window_started = true;
        s_last_store_ms = now_ms;
        return;
    }
    if (!s_dirty || (uint32_t)(now_ms - s_last_store_ms) < EATEN_TODAY_PERSIST_MS) {
        return;
    }
    s_last_store_ms = now_ms;
    eaten_today_persist();
}

void eaten_today_flush(void)
{
    if (s_dirty) {
        eaten_today_persist();
    }
}

void eaten_today_forget(void)
{
    s_forgotten = true;
    s_dirty = false;
    s_total_dg = 0;
}

static bool eaten_today_read_u32(const char *key, uint32_t *out)
{
    const config_port_t *cfg = config_port_get();
    char buf[16];
    char *end = NULL;
    unsigned long v;

    if (cfg == NULL || cfg->read(CONFIG_GROUP_EATEN, key, buf, sizeof(buf)) != PORT_OK) {
        return false;
    }
    v = strtoul(buf, &end, 10);
    if (end == buf || *end != '\0') {
        return false;
    }
    *out = (uint32_t)v;
    return true;
}

void eaten_today_init(uint32_t day_key)
{
    uint32_t day = 0u;
    uint32_t dg = 0u;
    uint32_t ver = 0u;
    bool ver_ok;

    eaten_today_test_reset();
    ver_ok = eaten_today_read_u32(CONFIG_KEY_EATEN_VER, &ver) &&
             ver == EATEN_TODAY_SCHEMA_VERSION;
    if (!ver_ok) {
        eaten_today_store_version();
    }
    if (eaten_today_read_u32(CONFIG_KEY_EATEN_DAY, &day) && !ver_ok) {
        /* Totals written by an older firmware may include calibration artefacts. */
        s_day = day_key;
        s_total_dg = 0;
        eaten_today_persist();
        return;
    }
    day = 0u;
    if (!eaten_today_read_u32(CONFIG_KEY_EATEN_DAY, &day) ||
        !eaten_today_read_u32(CONFIG_KEY_EATEN_DG, &dg)) {
        s_day = day_key;
        return;
    }
    if (day_key != 0u && day != 0u && day != day_key) {
        s_day = day_key;
        s_total_dg = 0;
        eaten_today_persist();
        return;
    }
    s_day = (day != 0u) ? day : day_key;
    s_total_dg = (weight_dg_t)dg;
}

static void eaten_today_rollover(uint32_t day_key)
{
    if (day_key == 0u) {
        return;
    }
    if (s_day == 0u) {
        s_day = day_key;
        s_dirty = true;        /* clock arrived: store with the next write */
    } else if (s_day != day_key) {
        s_day = day_key;
        s_total_dg = 0;
        eaten_today_persist();
    }
}

void eaten_today_reset(void)
{
    s_total_dg = 0;
    eaten_today_invalidate();
    eaten_today_persist();
}

void eaten_today_invalidate(void)
{
    s_ref_valid = false;
    s_rise = false;
    s_win_len = 0u;
    s_win_head = 0u;
}

/* Push a sample; true with the window mean when the last N samples agree
 * within the settle band. */
static bool eaten_today_settled(weight_dg_t dg, weight_dg_t *mean_out)
{
    weight_dg_t lo;
    weight_dg_t hi;
    int32_t sum = 0;
    unsigned i;

    s_win[s_win_head] = dg;
    s_win_head = (s_win_head + 1u) % EATEN_TODAY_SETTLE_SAMPLES;
    if (s_win_len < EATEN_TODAY_SETTLE_SAMPLES) {
        s_win_len++;
    }
    if (s_win_len < EATEN_TODAY_SETTLE_SAMPLES) {
        return false;
    }

    lo = s_win[0];
    hi = s_win[0];
    for (i = 0u; i < EATEN_TODAY_SETTLE_SAMPLES; i++) {
        if (s_win[i] < lo) {
            lo = s_win[i];
        }
        if (s_win[i] > hi) {
            hi = s_win[i];
        }
        sum += s_win[i];
    }
    if ((hi - lo) > EATEN_TODAY_SETTLE_BAND_DG) {
        return false;
    }

    *mean_out = (weight_dg_t)((sum + (int32_t)(EATEN_TODAY_SETTLE_SAMPLES / 2u)) /
                              (int32_t)EATEN_TODAY_SETTLE_SAMPLES);
    return true;
}

void eaten_today_on_idle_sample(weight_dg_t presented_dg, bool usable, uint32_t day_key)
{
    weight_dg_t level;

    eaten_today_rollover(day_key);

    if (!usable) {
        eaten_today_invalidate();
        return;
    }
    if (s_rise && ++s_rise_samples >= EATEN_TODAY_RISE_CONFIRM_SAMPLES) {
        s_ref_dg = s_rise_dg;   /* lasted: food added (top-up, drift up) */
        s_rise = false;
    }
    if (!eaten_today_settled(presented_dg, &level)) {
        return;
    }
    if (!s_ref_valid) {
        s_ref_dg = level;
        s_ref_valid = true;
        return;
    }

    if (level > s_ref_dg + EATEN_TODAY_SETTLE_BAND_DG) {
        if (!s_rise) {
            s_rise = true;      /* held: a press is not food (rule 5) */
            s_rise_dg = level;
            s_rise_samples = 0u;
        }
        return;
    }
    s_rise = false;             /* back down: the rise was transient */
    if (s_ref_dg - level >= EATEN_TODAY_MIN_EATEN_DG) {
        s_total_dg += s_ref_dg - level;
        s_ref_dg = level;
        s_dirty = true;        /* stored by eaten_today_poll / flush */
    }
}

weight_dg_t eaten_today_total_dg(void)
{
    return s_total_dg;
}

uint32_t eaten_today_day_key_now(void)
{
    time_local_t t;

    if (!time_local_now(&t)) {
        return 0u;
    }
    return (uint32_t)t.year * 10000u + (uint32_t)t.month * 100u + (uint32_t)t.day;
}

void eaten_today_test_reset(void)
{
    s_rise = false;
    s_rise_dg = 0;
    s_rise_samples = 0u;
    s_dirty = false;
    s_forgotten = false;
    s_window_started = false;
    s_last_store_ms = 0u;
    s_total_dg = 0;
    s_day = 0u;
    s_ref_dg = 0;
    s_ref_valid = false;
    s_win_len = 0u;
    s_win_head = 0u;
}
