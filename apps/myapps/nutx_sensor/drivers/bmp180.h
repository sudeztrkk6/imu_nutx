#ifndef __APPS_MYAPPS_NUTX_SENSOR_DRIVERS_BMP180_H
#define __APPS_MYAPPS_NUTX_SENSOR_DRIVERS_BMP180_H

#include <stdbool.h>
#include <stdint.h>

struct bmp180_data
{
  float pressure_pa;
  float altitude_m;
  float temperature_c;
};

struct bmp180_dev
{
  int fd;
  uint8_t addr;
  uint32_t freq_hz;
  bool ready;
  uint8_t oss;

  int16_t ac1;
  int16_t ac2;
  int16_t ac3;
  uint16_t ac4;
  uint16_t ac5;
  uint16_t ac6;
  int16_t b1;
  int16_t b2;
  int16_t mb;
  int16_t mc;
  int16_t md;
};

int bmp180_init(struct bmp180_dev *dev, int fd, uint8_t addr, uint32_t freq_hz);
int bmp180_read(struct bmp180_dev *dev, struct bmp180_data *out);

#endif
