#include "mag_qmc5883l.h"

#include "i2c_helpers.h"
#include "port_nuttx.h"

#define QMC_CONTROL_1_REG  0x09
#define QMC_CONTROL_2_REG  0x0a
#define QMC_SET_RESET_REG  0x0b

static int16_t be16_to_i16(uint8_t msb, uint8_t lsb)
{
  return (int16_t)(((uint16_t)msb << 8) | lsb);
}

int mag_qmc5883l_init(struct mag_qmc5883l_dev *dev, int fd, uint8_t addr,
                      uint32_t freq_hz)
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

  if (i2c_write_reg8(fd, addr, QMC_CONTROL_2_REG, 0x80, freq_hz) < 0)
    {
      return -1;
    }
  port_delay_ms(2);

  if (i2c_write_reg8(fd, addr, QMC_SET_RESET_REG, 0x01, freq_hz) < 0 ||
      i2c_write_reg8(fd, addr, QMC_CONTROL_1_REG, 0x1d, freq_hz) < 0)
    {
      return -1;
    }

  dev->ready = true;
  return 0;
}

int mag_qmc5883l_read(struct mag_qmc5883l_dev *dev,
                      struct mag_qmc5883l_sample *sample)
{
  uint8_t data[6];
  int ret;

  if (dev == NULL || sample == NULL || !dev->ready)
    {
      return -1;
    }

  ret = i2c_read_regs(dev->fd, dev->addr, 0x00, data, sizeof(data), dev->freq_hz);
  if (ret < 0)
    {
      ret = i2c_read_regs_with_stop(dev->fd, dev->addr, 0x00, data, sizeof(data),
                                    dev->freq_hz);
      if (ret < 0)
        {
          dev->ready = false;
          return -1;
        }
    }

  sample->x_raw = (float)be16_to_i16(data[1], data[0]);
  sample->y_raw = (float)be16_to_i16(data[3], data[2]);
  sample->z_raw = (float)be16_to_i16(data[5], data[4]);
  return 0;
}
