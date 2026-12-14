/*
 * Home Assistant MQTT discovery — spec/30-processes/mqtt-protocol.md
 */

#ifndef MQTT_HA_DISCOVERY_H
#define MQTT_HA_DISCOVERY_H

#include <stddef.h>

#define MQTT_HA_MANUFACTURER  "Xiaomi"
#define MQTT_HA_MODEL         "Smart Pet Food Feeder 2"

/* Room for the device block with a MQTT_DEVICE_ID_MAX_LEN id and a
 * FW_VERSION_MAX_LEN version (about 240 bytes). */
#define MQTT_HA_DEVICE_BLOCK_LEN 256u

/* "device":{identifiers, name, manufacturer, model, sw_version}.
 * Returns the length written, or -1 on bad arguments or a short buffer. */
int mqtt_ha_format_device_block(char *buf,
                                size_t len,
                                const char *device_id,
                                const char *sw_version);

int mqtt_ha_format_dispense_button_config(char *buf,
                                          size_t len,
                                          const char *device_id);

int mqtt_ha_format_bowl_error_config(char *buf,
                                     size_t len,
                                     const char *device_id);

int mqtt_ha_format_bowl_weight_config(char *buf,
                                      size_t len,
                                      const char *device_id);

int mqtt_ha_format_battery_config(char *buf,
                                  size_t len,
                                  const char *device_id);

int mqtt_ha_format_battery_voltage_config(char *buf,
                                          size_t len,
                                          const char *device_id);

int mqtt_ha_format_mains_config(char *buf,
                                size_t len,
                                const char *device_id);

int mqtt_ha_format_hopper_level_config(char *buf,
                                       size_t len,
                                       const char *device_id);

int mqtt_ha_format_device_timezone_config(char *buf,
                                          size_t len,
                                          const char *device_id);

int mqtt_ha_format_feeding_schedule_config(char *buf,
                                           size_t len,
                                           const char *device_id);

int mqtt_ha_format_dispense_completed_config(char *buf,
                                             size_t len,
                                             const char *device_id);

int mqtt_ha_format_weight_compensation_config(char *buf,
                                              size_t len,
                                              const char *device_id);

int mqtt_ha_format_overfill_protection_config(char *buf,
                                              size_t len,
                                              const char *device_id);

int mqtt_ha_format_overfill_threshold_g_config(char *buf,
                                               size_t len,
                                               const char *device_id);

void mqtt_ha_discovery_schedule(const char *device_id);

#endif /* MQTT_HA_DISCOVERY_H */
