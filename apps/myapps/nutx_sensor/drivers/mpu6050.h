#ifndef __APPS_MYAPPS_NUTX_SENSOR_DRIVERS_MPU6050_H
#define __APPS_MYAPPS_NUTX_SENSOR_DRIVERS_MPU6050_H

#include <stdbool.h>
#include <stdint.h>

struct mpu6050_sample
{
  float ax_g;
  float ay_g;
  float az_g;
  float gx_dps;
  float gy_dps;
  float gz_dps;
  float temp_c;
};

struct mpu6050_dev
{
  int fd;
  uint8_t addr;
  uint32_t freq_hz;
  bool ready;
};

int mpu6050_init(struct mpu6050_dev *dev, int fd, uint8_t addr, uint32_t freq_hz);
int mpu6050_read(struct mpu6050_dev *dev, struct mpu6050_sample *sample);

#endif
