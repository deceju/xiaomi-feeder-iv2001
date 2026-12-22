/*
 * MQTT packet read framing — spec/30-processes/mqtt-protocol.md § Packet reads
 */

#include "mqtt_frame.h"

#include <stddef.h>

void mqtt_frame_reset(mqtt_frame_t *f)
{
    if (f == NULL) {
        return;
    }
    f->state = MQTT_FRAME_HEADER;
    f->header = 0u;
    f->length_bytes = 0u;
    f->remaining = 0u;
    f->multiplier = 1u;
}

int mqtt_frame_read_timeout(const mqtt_frame_t *f, int caller_timeout_ms)
{
    if (f == NULL || f->state == MQTT_FRAME_HEADER) {
        return caller_timeout_ms;
    }
    return caller_timeout_ms > MQTT_PACKET_REST_MS ? caller_timeout_ms : MQTT_PACKET_REST_MS;
}

static mqtt_frame_result_t mqtt_frame_cut(mqtt_frame_t *f, int len, int rc)
{
    mqtt_frame_result_t r;

    r.cut = 1;
    r.header = f->header;
    r.got = rc > 0 ? rc : 0;
    r.want = len;
    mqtt_frame_reset(f);
    return r;
}

mqtt_frame_result_t mqtt_frame_after_read(mqtt_frame_t *f, const uint8_t *buf, int len, int rc)
{
    mqtt_frame_result_t ok = { 0, 0u, 0, 0 };

    if (f == NULL) {
        return ok;
    }

    switch (f->state) {
    case MQTT_FRAME_HEADER:
        if (rc == 1 && len == 1 && buf != NULL) {
            f->header = buf[0];
            f->state = MQTT_FRAME_LENGTH;
            f->length_bytes = 0u;
            f->remaining = 0u;
            f->multiplier = 1u;
        }
        return ok;   /* nothing consumed is not a cut */

    case MQTT_FRAME_LENGTH:
        if (rc != 1 || buf == NULL || f->length_bytes >= 4u) {
            return mqtt_frame_cut(f, len, rc);
        }
        f->remaining += (uint32_t)(buf[0] & 0x7Fu) * f->multiplier;
        f->multiplier *= 128u;
        f->length_bytes++;
        if ((buf[0] & 0x80u) == 0u) {
            f->state = (f->remaining > 0u) ? MQTT_FRAME_BODY : MQTT_FRAME_HEADER;
        }
        return ok;

    case MQTT_FRAME_BODY:
    default:
        if (rc != len) {
            return mqtt_frame_cut(f, len, rc);
        }
        mqtt_frame_reset(f);
        return ok;
    }
}
