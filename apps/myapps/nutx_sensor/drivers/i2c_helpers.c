#include "i2c_helpers.h"

#include <errno.h>
#include <fcntl.h>
#include <nuttx/i2c/i2c_master.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>

static int i2c_transfer_msgs(int fd, struct i2c_msg_s *msgs, int msgc)
{
  struct i2c_transfer_s xfer;
  xfer.msgv = msgs;
  xfer.msgc = msgc;

  if (ioctl(fd, I2CIOC_TRANSFER, (unsigned long)((uintptr_t)&xfer)) < 0)
    {
      return -errno;
    }

  return 0;
}

int i2c_open_bus(int bus)
{
  char devpath[16];
  snprintf(devpath, sizeof(devpath), "/dev/i2c%d", bus);

  int fd = open(devpath, O_RDWR);
  if (fd < 0)
    {
      return -errno;
    }

  return fd;
}

void i2c_close_bus(int fd)
{
  if (fd >= 0)
    {
      close(fd);
    }
}

int i2c_probe(int fd, uint8_t addr, uint32_t freq_hz)
{
  uint8_t dummy = 0;
  struct i2c_msg_s msg;
  msg.frequency = freq_hz;
  msg.addr = addr;
  msg.flags = 0;
  msg.buffer = &dummy;
  msg.length = 0;
  return i2c_transfer_msgs(fd, &msg, 1);
}

int i2c_write_reg8(int fd, uint8_t addr, uint8_t reg, uint8_t value,
                   uint32_t freq_hz)
{
  uint8_t tx[2];
  tx[0] = reg;
  tx[1] = value;

  struct i2c_msg_s msg;
  msg.frequency = freq_hz;
  msg.addr = addr;
  msg.flags = 0;
  msg.buffer = tx;
  msg.length = sizeof(tx);

  return i2c_transfer_msgs(fd, &msg, 1);
}

int i2c_read_regs(int fd, uint8_t addr, uint8_t reg, uint8_t *buffer,
                  size_t length, uint32_t freq_hz)
{
  struct i2c_msg_s msgs[2];

  msgs[0].frequency = freq_hz;
  msgs[0].addr = addr;
  msgs[0].flags = 0;
  msgs[0].buffer = &reg;
  msgs[0].length = 1;

  msgs[1].frequency = freq_hz;
  msgs[1].addr = addr;
  msgs[1].flags = I2C_M_READ;
  msgs[1].buffer = buffer;
  msgs[1].length = length;

  return i2c_transfer_msgs(fd, msgs, 2);
}

int i2c_read_regs_with_stop(int fd, uint8_t addr, uint8_t reg, uint8_t *buffer,
                            size_t length, uint32_t freq_hz)
{
  struct i2c_msg_s tx;
  tx.frequency = freq_hz;
  tx.addr = addr;
  tx.flags = 0;
  tx.buffer = &reg;
  tx.length = 1;

  int ret = i2c_transfer_msgs(fd, &tx, 1);
  if (ret < 0)
    {
      return ret;
    }

  struct i2c_msg_s rx;
  rx.frequency = freq_hz;
  rx.addr = addr;
  rx.flags = I2C_M_READ;
  rx.buffer = buffer;
  rx.length = length;

  return i2c_transfer_msgs(fd, &rx, 1);
}
