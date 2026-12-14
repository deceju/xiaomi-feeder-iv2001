#ifndef FAKE_CONFIG_PORT_H
#define FAKE_CONFIG_PORT_H

#include <stdbool.h>

#include "config_port.h"

void fake_config_port_reset(void);
const config_port_t *fake_config_port_get(void);
/* String writes since start (flash wear checks). */
unsigned fake_config_port_write_count(void);
/* Every string write fails with PORT_ERR_IO until cleared (reset clears it). */
void fake_config_port_set_write_fail(bool fail);

#endif /* FAKE_CONFIG_PORT_H */
