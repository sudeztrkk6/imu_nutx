#include "mpu6050.h"

#include "i2c_helpers.h"
#include "port_nuttx.h"

#include <stddef.h>

#define MPU6050_PWR_MGMT_1    0x6b
#define MPU6050_SMPLRT_DIV    0x19
#define MPU6050_CONFIG        0x1a
#define MPU6050_GYRO_CONFIG   0x1b
#define MPU6050_ACCEL_CONFIG  0x1c
#define MPU6050_INT_PIN_CFG   0x37
#define MPU6050_ACCEL_XOUT_H  0x3b
#define MPU6050_USER_CTRL     0x6a

#define ACCEL_SCALE_G   16384.0f
#define GYRO_SCALE_DPS    131.0f

static int16_t be16_to_i16(uint8_t msb, uint8_t lsb)
{
  return (int16_t)(((uint16_t)msb << 8) | lsb);
}

int mpu6050_init(struct mpu6050_dev *dev, int fd, uint8_t addr, uint32_t freq_hz)
{
  if (dev == NULL)
    {
      return -1;
    }

  dev->fd = fd;
  dev->addr = addr;
  dev->freq_hz = freq_hz;
  dev->ready = false;

  if (i2c_probe(fd, addr, freq_hz) < 0)
    {
      return -1;
    }

  if (i2c_write_reg8(fd, addr, MPU6050_PWR_MGMT_1, 0x80, freq_hz) < 0)
    {
      return -1;
    }
  port_delay_ms(100);

  if (i2c_write_reg8(fd, addr, MPU6050_PWR_MGMT_1, 0x00, freq_hz) < 0 ||
      i2c_write_reg8(fd, addr, MPU6050_USER_CTRL, 0x00, freq_hz) < 0 ||
      i2c_write_reg8(fd, addr, MPU6050_SMPLRT_DIV, 0x07, freq_hz) < 0 ||
      i2c_write_reg8(fd, addr, MPU6050_CONFIG, 0x03, freq_hz) < 0 ||
      i2c_write_reg8(fd, addr, MPU6050_GYRO_CONFIG, 0x00, freq_hz) < 0 ||
      i2c_write_reg8(fd, addr, MPU6050_ACCEL_CONFIG, 0x00, freq_hz) < 0 ||
      i2c_write_reg8(fd, addr, MPU6050_INT_PIN_CFG, 0x02, freq_hz) < 0)
    {
      return -1;
    }

  dev->ready = true;
  return 0;
}

int mpu6050_read(struct mpu6050_dev *dev, struct mpu6050_sample *sample)
{
  uint8_t data[14];
  int16_t ax_raw;
  int16_t ay_raw;
  int16_t az_raw;
  int16_t temp_raw;
  int16_t gx_raw;
  int16_t gy_raw;
  int16_t gz_raw;

  if (dev == NULL || sample == NULL || !dev->ready)
    {
      return -1;
    }

  if (i2c_read_regs(dev->fd, dev->addr, MPU6050_ACCEL_XOUT_H, data, sizeof(data),
                    dev->freq_hz) < 0)
    {
      dev->ready = false;
      return -1;
    }

  ax_raw = be16_to_i16(data[0], data[1]);
  ay_raw = be16_to_i16(data[2], data[3]);
  az_raw = be16_to_i16(data[4], data[5]);
  temp_raw = be16_to_i16(data[6], data[7]);
  gx_raw = be16_to_i16(data[8], data[9]);
  gy_raw = be16_to_i16(data[10], data[11]);
  gz_raw = be16_to_i16(data[12], data[13]);

  sample->ax_g = (float)ax_raw / ACCEL_SCALE_G;
  sample->ay_g = (float)ay_raw / ACCEL_SCALE_G;
  sample->az_g = (float)az_raw / ACCEL_SCALE_G;
  sample->gx_dps = (float)gx_raw / GYRO_SCALE_DPS;
  sample->gy_dps = (float)gy_raw / GYRO_SCALE_DPS;
  sample->gz_dps = (float)gz_raw / GYRO_SCALE_DPS;
  sample->temp_c = (float)temp_raw / 340.0f + 36.53f;

  return 0;
}
