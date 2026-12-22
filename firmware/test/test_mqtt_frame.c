/* Tests: spec/30-processes/mqtt-protocol.md § Packet reads */

#include <stdint.h>

#include "unity.h"

#include "mqtt_frame.h"

static mqtt_frame_t s_f;

static mqtt_frame_result_t read_bytes(const uint8_t *bytes, int len, int rc)
{
    return mqtt_frame_after_read(&s_f, bytes, len, rc);
}

/* Regression: a 10 ms read caught a PINGRESP header byte, the length read got
 * 0 ms left and gave up, the stream shifted and the next PUBACK was lost
 * ("no PUBACK in 4000 ms (reads ok=2 short=1)"). */
void test_mqtt_frame_started_packet_gets_the_rest_deadline(void)
{
    const uint8_t pingresp[2] = { 0xD0u, 0x00u };

    mqtt_frame_reset(&s_f);
    TEST_ASSERT_EQUAL_INT(10, mqtt_frame_read_timeout(&s_f, 10));
    TEST_ASSERT_EQUAL_INT(0, read_bytes(&pingresp[0], 1, 1).cut);
    TEST_ASSERT_EQUAL_INT(MQTT_PACKET_REST_MS, mqtt_frame_read_timeout(&s_f, 0));
    TEST_ASSERT_EQUAL_INT(0, read_bytes(&pingresp[1], 1, 1).cut);
    /* rem_len 0: packet complete, back to the caller's deadline */
    TEST_ASSERT_EQUAL_INT(10, mqtt_frame_read_timeout(&s_f, 10));
}

void test_mqtt_frame_puback_body_uses_rest_deadline_then_header_again(void)
{
    const uint8_t puback[4] = { 0x40u, 0x02u, 0x12u, 0x34u };

    mqtt_frame_reset(&s_f);
    (void)read_bytes(&puback[0], 1, 1);
    (void)read_bytes(&puback[1], 1, 1);
    TEST_ASSERT_EQUAL_INT(MQTT_PACKET_REST_MS, mqtt_frame_read_timeout(&s_f, 5));
    TEST_ASSERT_EQUAL_INT(0, read_bytes(&puback[2], 2, 2).cut);
    TEST_ASSERT_EQUAL_INT(5, mqtt_frame_read_timeout(&s_f, 5));
    TEST_ASSERT_EQUAL_INT(3000, mqtt_frame_read_timeout(&s_f, 3000));
}

void test_mqtt_frame_header_timeout_is_not_a_cut(void)
{
    mqtt_frame_reset(&s_f);
    TEST_ASSERT_EQUAL_INT(0, read_bytes(NULL, 1, -2).cut);
    TEST_ASSERT_EQUAL_INT(10, mqtt_frame_read_timeout(&s_f, 10));
}

void test_mqtt_frame_short_body_is_reported_as_cut(void)
{
    const uint8_t hdr[2] = { 0x30u, 0x40u };   /* PUBLISH, 64 bytes */
    uint8_t body[64] = { 0 };
    mqtt_frame_result_t r;

    mqtt_frame_reset(&s_f);
    (void)read_bytes(&hdr[0], 1, 1);
    (void)read_bytes(&hdr[1], 1, 1);
    r = read_bytes(body, 64, 3);
    TEST_ASSERT_EQUAL_INT(1, r.cut);
    TEST_ASSERT_EQUAL_HEX8(0x30u, r.header);
    TEST_ASSERT_EQUAL_INT(3, r.got);
    TEST_ASSERT_EQUAL_INT(64, r.want);
    TEST_ASSERT_EQUAL_INT(10, mqtt_frame_read_timeout(&s_f, 10));   /* reset */
}

void test_mqtt_frame_lost_length_byte_is_a_cut(void)
{
    const uint8_t hdr = 0xD0u;
    mqtt_frame_result_t r;

    mqtt_frame_reset(&s_f);
    (void)read_bytes(&hdr, 1, 1);
    r = read_bytes(NULL, 1, -2);
    TEST_ASSERT_EQUAL_INT(1, r.cut);
    TEST_ASSERT_EQUAL_INT(0, r.got);
    TEST_ASSERT_EQUAL_INT(1, r.want);
}

void test_mqtt_frame_multi_byte_length(void)
{
    const uint8_t hdr[3] = { 0x30u, 0xC8u, 0x01u };   /* 200 bytes */
    uint8_t body[200] = { 0 };

    mqtt_frame_reset(&s_f);
    (void)read_bytes(&hdr[0], 1, 1);
    (void)read_bytes(&hdr[1], 1, 1);
    TEST_ASSERT_EQUAL_INT(MQTT_PACKET_REST_MS, mqtt_frame_read_timeout(&s_f, 1));
    (void)read_bytes(&hdr[2], 1, 1);
    TEST_ASSERT_EQUAL_INT(0, read_bytes(body, 200, 200).cut);
    TEST_ASSERT_EQUAL_INT(1, mqtt_frame_read_timeout(&s_f, 1));
}
