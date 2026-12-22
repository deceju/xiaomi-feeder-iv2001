/*
 * MQTT packet read framing — spec/30-processes/mqtt-protocol.md § Packet reads
 *
 * Follows the client's reads (header byte, remaining-length bytes, body) so a
 * packet whose header byte was read is always finished with a long enough
 * deadline, and a packet cut anyway is reported (the stream is then shifted).
 */

#ifndef MQTT_FRAME_H
#define MQTT_FRAME_H

#include <stdint.h>

#define MQTT_PACKET_REST_MS 2000   /* [tune] */

typedef enum {
    MQTT_FRAME_HEADER = 0,
    MQTT_FRAME_LENGTH,
    MQTT_FRAME_BODY,
} mqtt_frame_state_t;

typedef struct {
    mqtt_frame_state_t state;
    uint8_t header;
    uint8_t length_bytes;
    uint32_t remaining;
    uint32_t multiplier;
} mqtt_frame_t;

typedef struct {
    int cut;             /* 1: the packet was cut after its header byte */
    uint8_t header;
    int got;             /* bytes of the cut read that arrived */
    int want;            /* bytes that read asked for */
} mqtt_frame_result_t;

void mqtt_frame_reset(mqtt_frame_t *f);
/* Deadline for the next read: the caller's, or at least MQTT_PACKET_REST_MS
 * once a packet has started. */
int mqtt_frame_read_timeout(const mqtt_frame_t *f, int caller_timeout_ms);
/* Account for a read of `len` bytes that returned `rc` (>0 bytes, <=0 none). */
mqtt_frame_result_t mqtt_frame_after_read(mqtt_frame_t *f, const uint8_t *buf, int len, int rc);

#endif /* MQTT_FRAME_H */
