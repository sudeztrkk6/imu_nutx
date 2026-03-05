#ifndef __APPS_MYAPPS_NUTX_SENSOR_PORTS_PORT_NUTTX_H
#define __APPS_MYAPPS_NUTX_SENSOR_PORTS_PORT_NUTTX_H

#include <stdint.h>

uint64_t port_millis(void);
void port_delay_ms(uint32_t ms);

#endif
