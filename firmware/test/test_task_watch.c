/* Tests: spec/30-processes/health-monitoring.md § Task watch */

#include <string.h>

#include "unity.h"

#include "fake_config_port.h"
#include "feed_history.h"
#include "problem.h"
#include "task_watch.h"

void test_task_watch_reports_stall_once_and_resume(void)
{
    fake_config_port_reset();
    feed_history_test_reset();
    problem_test_reset();
    task_watch_test_reset();

    task_watch_beat(TASK_WATCH_MOTOR);
    TEST_ASSERT_FALSE(task_watch_check(TASK_WATCH_MOTOR, 1000u));
    task_watch_beat(TASK_WATCH_MOTOR);
    TEST_ASSERT_FALSE(task_watch_check(TASK_WATCH_MOTOR, 30000u));
    TEST_ASSERT_FALSE(task_watch_check(TASK_WATCH_MOTOR, 30000u + TASK_WATCH_STALL_MS - 1u));
    TEST_ASSERT_TRUE(task_watch_check(TASK_WATCH_MOTOR, 30000u + TASK_WATCH_STALL_MS));
    TEST_ASSERT_TRUE(task_watch_check(TASK_WATCH_MOTOR, 200000u));
    TEST_ASSERT_TRUE(problem_is_set(PROBLEM_TASK_STALL));
    TEST_ASSERT_EQUAL_UINT32(1u, feed_counter_get(FEED_COUNTER_STALLS));

    task_watch_beat(TASK_WATCH_MOTOR);
    TEST_ASSERT_FALSE(task_watch_check(TASK_WATCH_MOTOR, 200500u));
    TEST_ASSERT_TRUE(problem_is_set(PROBLEM_TASK_STALL));      /* latched */
}

/* The detail keeps when and how long, for when the log ring has rolled over. */
void test_task_watch_detail_records_time_and_duration(void)
{
    char text[160];

    fake_config_port_reset();
    feed_history_test_reset();
    problem_test_reset();
    task_watch_test_reset();

    /* last beat at 41 h 12 min of uptime */
    task_watch_beat(TASK_WATCH_MQTT);
    TEST_ASSERT_FALSE(task_watch_check(TASK_WATCH_MQTT, 148320000u));
    TEST_ASSERT_TRUE(task_watch_check(TASK_WATCH_MQTT, 148320000u + TASK_WATCH_STALL_MS));
    TEST_ASSERT_TRUE(problem_format_text(text, sizeof(text)) > 0);
    TEST_ASSERT_NOT_NULL(strstr(text, "mqtt_io blocked since 41:12"));

    task_watch_beat(TASK_WATCH_MQTT);
    TEST_ASSERT_FALSE(task_watch_check(TASK_WATCH_MQTT, 148320000u + 74000u));
    TEST_ASSERT_TRUE(problem_format_text(text, sizeof(text)) > 0);
    TEST_ASSERT_NOT_NULL(strstr(text, "mqtt_io blocked 74 s at 41:12"));
}
