#ifndef __APPS_MYAPPS_NUTX_SENSOR_DRIVERS_I2C_HELPERS_H
#define __APPS_MYAPPS_NUTX_SENSOR_DRIVERS_I2C_HELPERS_H

#include <stddef.h>
#include <stdint.h>

int i2c_open_bus(int bus);
void i2c_close_bus(int fd);

int i2c_probe(int fd, uint8_t addr, uint32_t freq_hz);
int i2c_write_reg8(int fd, uint8_t addr, uint8_t reg, uint8_t value,
                   uint32_t freq_hz);
int i2c_read_regs(int fd, uint8_t addr, uint8_t reg, uint8_t *buffer,
                  size_t length, uint32_t freq_hz);
int i2c_read_regs_with_stop(int fd, uint8_t addr, uint8_t reg, uint8_t *buffer,
                            size_t length, uint32_t freq_hz);

#endif
