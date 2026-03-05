#include "core.h"

#include "i2c_helpers.h"
#include "port_nuttx.h"

#include <stdio.h>
#include <string.h>

#define SENSOR_I2C_FREQ_HZ  100000U

#define MPU6050_ADDR   0x68
#define QMC5883L_ADDR  0x0d
#define HMC5883L_ADDR  0x1e
#define QMC5883P_ADDR  0x2c

static void core_reset_mag(struct sensor_core *core)
{
  core->mag_kind = MAG_KIND_NONE;
  core->mag_addr = 0x00;
}

static int core_init_magnetometer(struct sensor_core *core)
{
  core_reset_mag(core);

  if (mag_qmc5883l_init(&core->qmc5883l, core->i2c_fd, QMC5883L_ADDR,
                        core->i2c_freq_hz) == 0)
    {
      core->mag_kind = MAG_KIND_QMC5883L;
      core->mag_addr = QMC5883L_ADDR;
      return 0;
    }

  if (mag_hmc5883l_init(&core->hmc5883l, core->i2c_fd, HMC5883L_ADDR,
                        core->i2c_freq_hz) == 0)
    {
      core->mag_kind = MAG_KIND_HMC5883L;
      core->mag_addr = HMC5883L_ADDR;
      return 0;
    }

  if (mag_qmc5883p_init(&core->qmc5883p, core->i2c_fd, QMC5883P_ADDR,
                        core->i2c_freq_hz) == 0)
    {
      core->mag_kind = MAG_KIND_QMC5883P;
      core->mag_addr = QMC5883P_ADDR;
      return 0;
    }

  return -1;
}

const char *core_mag_kind_str(enum mag_kind_e kind)
{
  switch (kind)
    {
      case MAG_KIND_QMC5883L:
        return "QMC5883L";
      case MAG_KIND_HMC5883L:
        return "HMC5883L/clone";
      case MAG_KIND_QMC5883P:
        return "QMC5883P";
      case MAG_KIND_NONE:
      default:
        return "None";
    }
}

int core_init(struct sensor_core *core, int bus)
{
  int ret;

  if (core == NULL)
    {
      return -1;
    }

  memset(core, 0, sizeof(*core));
  core->i2c_fd = -1;
  core->bus = bus;
  core->i2c_freq_hz = SENSOR_I2C_FREQ_HZ;
  core->start_ms = port_millis();

  core->i2c_fd = i2c_open_bus(bus);
  if (core->i2c_fd < 0)
    {
      printf("[INIT] cannot open /dev/i2c%d (%d)\n", bus, core->i2c_fd);
      return core->i2c_fd;
    }

  printf("[INIT] I2C bus: /dev/i2c%d\n", bus);
  printf("[I2C] 0x68:%s 0x0D:%s 0x1E:%s 0x2C:%s\n",
         i2c_probe(core->i2c_fd, MPU6050_ADDR, core->i2c_freq_hz) == 0 ? "YES" : "NO",
         i2c_probe(core->i2c_fd, QMC5883L_ADDR, core->i2c_freq_hz) == 0 ? "YES" : "NO",
         i2c_probe(core->i2c_fd, HMC5883L_ADDR, core->i2c_freq_hz) == 0 ? "YES" : "NO",
         i2c_probe(core->i2c_fd, QMC5883P_ADDR, core->i2c_freq_hz) == 0 ? "YES" : "NO");

  ret = mpu6050_init(&core->mpu, core->i2c_fd, MPU6050_ADDR, core->i2c_freq_hz);
  printf("[MPU6050] status: %s\n", ret == 0 ? "READY" : "NOT FOUND");

  ret = bmp180_init(&core->bmp, core->i2c_fd, 0x77, core->i2c_freq_hz);
  printf("[BMP180] status: %s\n", ret == 0 ? "READY" : "NOT FOUND");

  ret = core_init_magnetometer(core);
  printf("[MAG] detected: %s (addr=0x%02X)\n",
         core_mag_kind_str(core->mag_kind),
         core->mag_addr);

  core->last_mag_reinit_ms = core->start_ms;
  return 0;
}

void core_deinit(struct sensor_core *core)
{
  if (core == NULL)
    {
      return;
    }

  i2c_close_bus(core->i2c_fd);
  core->i2c_fd = -1;
}

static int core_read_mag(struct sensor_core *core, struct sensor_snapshot *snap)
{
  switch (core->mag_kind)
    {
      case MAG_KIND_QMC5883L:
        {
          struct mag_qmc5883l_sample smp;
          if (mag_qmc5883l_read(&core->qmc5883l, &smp) < 0)
            {
              return -1;
            }

          snap->mag_x_raw = smp.x_raw;
          snap->mag_y_raw = smp.y_raw;
          snap->mag_z_raw = smp.z_raw;
          return 0;
        }

      case MAG_KIND_HMC5883L:
        {
          struct mag_hmc5883l_sample smp;
          if (mag_hmc5883l_read(&core->hmc5883l, &smp) < 0)
            {
              return -1;
            }

          snap->mag_x_raw = smp.x_raw;
          snap->mag_y_raw = smp.y_raw;
          snap->mag_z_raw = smp.z_raw;
          return 0;
        }

      case MAG_KIND_QMC5883P:
        {
          struct mag_qmc5883p_sample smp;
          if (mag_qmc5883p_read(&core->qmc5883p, &smp) < 0)
            {
              return -1;
            }

          snap->mag_x_raw = smp.x_raw;
          snap->mag_y_raw = smp.y_raw;
          snap->mag_z_raw = smp.z_raw;
          return 0;
        }

      case MAG_KIND_NONE:
      default:
        return -1;
    }
}

int core_read_snapshot(struct sensor_core *core, struct sensor_snapshot *snap)
{
  uint64_t now_ms;
  struct bmp180_data bmp;

  if (core == NULL || snap == NULL)
    {
      return -1;
    }

  memset(snap, 0, sizeof(*snap));
  now_ms = port_millis();
  snap->t_ms = now_ms - core->start_ms;

  if (mpu6050_read(&core->mpu, &snap->imu) == 0)
    {
      snap->imu_ok = true;
    }
  else
    {
      snap->imu_ok = false;
    }

  snap->mag_kind = core->mag_kind;
  snap->mag_addr = core->mag_addr;
  if (core_read_mag(core, snap) == 0)
    {
      snap->mag_ok = true;
    }
  else
    {
      snap->mag_ok = false;
      if (now_ms - core->last_mag_reinit_ms >= 1000U)
        {
          core_init_magnetometer(core);
          core->last_mag_reinit_ms = now_ms;
          snap->mag_kind = core->mag_kind;
          snap->mag_addr = core->mag_addr;
        }
    }

  if (bmp180_read(&core->bmp, &bmp) == 0)
    {
      snap->bmp_ok = true;
      snap->pressure_pa = bmp.pressure_pa;
      snap->altitude_m = bmp.altitude_m;
      snap->bmp_temp_c = bmp.temperature_c;
    }
  else
    {
      snap->bmp_ok = false;
    }

  return 0;
}
