#include "bmp180.h"

#include "i2c_helpers.h"
#include "port_nuttx.h"

#include <math.h>
#include <stddef.h>

#define BMP180_REG_CALIB_START  0xaa
#define BMP180_REG_CTRL         0xf4
#define BMP180_REG_RESULT       0xf6

#define BMP180_CMD_TEMP         0x2e
#define BMP180_CMD_PRESSURE     0x34

static int16_t be16_to_i16(uint8_t msb, uint8_t lsb)
{
  return (int16_t)(((uint16_t)msb << 8) | lsb);
}

static uint16_t be16_to_u16(uint8_t msb, uint8_t lsb)
{
  return (uint16_t)(((uint16_t)msb << 8) | lsb);
}

static int bmp180_read_uncomp_temp(struct bmp180_dev *dev, int32_t *ut)
{
  uint8_t buf[2];

  if (i2c_write_reg8(dev->fd, dev->addr, BMP180_REG_CTRL, BMP180_CMD_TEMP,
                     dev->freq_hz) < 0)
    {
      return -1;
    }

  port_delay_ms(5);

  if (i2c_read_regs(dev->fd, dev->addr, BMP180_REG_RESULT, buf, 2, dev->freq_hz) < 0)
    {
      return -1;
    }

  *ut = (int32_t)be16_to_u16(buf[0], buf[1]);
  return 0;
}

static int bmp180_read_uncomp_pressure(struct bmp180_dev *dev, int32_t *up)
{
  uint8_t buf[3];
  uint8_t cmd = (uint8_t)(BMP180_CMD_PRESSURE + (dev->oss << 6));

  if (i2c_write_reg8(dev->fd, dev->addr, BMP180_REG_CTRL, cmd, dev->freq_hz) < 0)
    {
      return -1;
    }

  switch (dev->oss)
    {
      case 0:
        port_delay_ms(5);
        break;
      case 1:
        port_delay_ms(8);
        break;
      case 2:
        port_delay_ms(14);
        break;
      default:
        port_delay_ms(26);
        break;
    }

  if (i2c_read_regs(dev->fd, dev->addr, BMP180_REG_RESULT, buf, 3, dev->freq_hz) < 0)
    {
      return -1;
    }

  *up = ((((int32_t)buf[0] << 16) | ((int32_t)buf[1] << 8) | (int32_t)buf[2]) >>
         (8 - dev->oss));
  return 0;
}

int bmp180_init(struct bmp180_dev *dev, int fd, uint8_t addr, uint32_t freq_hz)
{
  uint8_t calib[22];

  if (dev == NULL)
    {
      return -1;
    }

  dev->fd = fd;
  dev->addr = addr;
  dev->freq_hz = freq_hz;
  dev->ready = false;
  dev->oss = 0;

  if (i2c_probe(fd, addr, freq_hz) < 0)
    {
      return -1;
    }

  if (i2c_read_regs(fd, addr, BMP180_REG_CALIB_START, calib, sizeof(calib), freq_hz) < 0)
    {
      return -1;
    }

  dev->ac1 = be16_to_i16(calib[0], calib[1]);
  dev->ac2 = be16_to_i16(calib[2], calib[3]);
  dev->ac3 = be16_to_i16(calib[4], calib[5]);
  dev->ac4 = be16_to_u16(calib[6], calib[7]);
  dev->ac5 = be16_to_u16(calib[8], calib[9]);
  dev->ac6 = be16_to_u16(calib[10], calib[11]);
  dev->b1 = be16_to_i16(calib[12], calib[13]);
  dev->b2 = be16_to_i16(calib[14], calib[15]);
  dev->mb = be16_to_i16(calib[16], calib[17]);
  dev->mc = be16_to_i16(calib[18], calib[19]);
  dev->md = be16_to_i16(calib[20], calib[21]);

  dev->ready = true;
  return 0;
}

int bmp180_read(struct bmp180_dev *dev, struct bmp180_data *out)
{
  int32_t ut;
  int32_t up;
  int32_t x1;
  int32_t x2;
  int32_t b5;
  int32_t b6;
  int32_t x3;
  int32_t b3;
  uint32_t b4;
  uint32_t b7;
  int32_t pressure;
  int32_t temp_d10;

  if (dev == NULL || out == NULL || !dev->ready)
    {
      return -1;
    }

  if (bmp180_read_uncomp_temp(dev, &ut) < 0 || bmp180_read_uncomp_pressure(dev, &up) < 0)
    {
      dev->ready = false;
      return -1;
    }

  x1 = ((ut - (int32_t)dev->ac6) * (int32_t)dev->ac5) >> 15;
  x2 = ((int32_t)dev->mc << 11) / (x1 + (int32_t)dev->md);
  b5 = x1 + x2;
  temp_d10 = (b5 + 8) >> 4;

  b6 = b5 - 4000;
  x1 = ((int32_t)dev->b2 * ((b6 * b6) >> 12)) >> 11;
  x2 = ((int32_t)dev->ac2 * b6) >> 11;
  x3 = x1 + x2;
  b3 = (((((int32_t)dev->ac1 * 4 + x3) << dev->oss) + 2) >> 2);

  x1 = ((int32_t)dev->ac3 * b6) >> 13;
  x2 = ((int32_t)dev->b1 * ((b6 * b6) >> 12)) >> 16;
  x3 = ((x1 + x2) + 2) >> 2;
  b4 = ((uint32_t)dev->ac4 * (uint32_t)(x3 + 32768)) >> 15;
  b7 = ((uint32_t)up - (uint32_t)b3) * (uint32_t)(50000U >> dev->oss);

  if (b7 < 0x80000000U)
    {
      pressure = (int32_t)((b7 << 1) / b4);
    }
  else
    {
      pressure = (int32_t)((b7 / b4) << 1);
    }

  x1 = (pressure >> 8) * (pressure >> 8);
  x1 = (x1 * 3038) >> 16;
  x2 = (-7357 * pressure) >> 16;
  pressure += ((x1 + x2 + 3791) >> 4);

  if (pressure <= 0)
    {
      dev->ready = false;
      return -1;
    }

  out->pressure_pa = (float)pressure;
  out->temperature_c = (float)temp_d10 / 10.0f;
  out->altitude_m = 44330.0f *
                    (1.0f - powf(out->pressure_pa / 101325.0f, 0.19029495718f));
  return 0;
}
