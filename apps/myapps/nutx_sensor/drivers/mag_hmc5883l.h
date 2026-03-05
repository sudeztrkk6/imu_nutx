#ifndef __APPS_MYAPPS_NUTX_SENSOR_DRIVERS_MAG_HMC5883L_H
#define __APPS_MYAPPS_NUTX_SENSOR_DRIVERS_MAG_HMC5883L_H

#include <stdbool.h>
#include <stdint.h>

struct mag_hmc5883l_sample
{
  float x_raw;
  float y_raw;
  float z_raw;
};

struct mag_hmc5883l_dev
{
  int fd;
  uint8_t addr;
  uint32_t freq_hz;
  bool ready;
};

int mag_hmc5883l_init(struct mag_hmc5883l_dev *dev, int fd, uint8_t addr,
                      uint32_t freq_hz);
int mag_hmc5883l_read(struct mag_hmc5883l_dev *dev,
                      struct mag_hmc5883l_sample *sample);

#endif
