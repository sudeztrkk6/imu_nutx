#ifndef __APPS_MYAPPS_NUTX_SENSOR_CORE_CORE_H
#define __APPS_MYAPPS_NUTX_SENSOR_CORE_CORE_H

#include <stdbool.h>
#include <stdint.h>

#include "bmp180.h"
#include "mag_hmc5883l.h"
#include "mag_qmc5883l.h"
#include "mag_qmc5883p.h"
#include "mpu6050.h"

enum mag_kind_e
{
  MAG_KIND_NONE = 0,
  MAG_KIND_QMC5883L,
  MAG_KIND_HMC5883L,
  MAG_KIND_QMC5883P
};

struct sensor_snapshot
{
  uint64_t t_ms;
  bool imu_ok;
  struct mpu6050_sample imu;

  bool mag_ok;
  enum mag_kind_e mag_kind;
  uint8_t mag_addr;
  float mag_x_raw;
  float mag_y_raw;
  float mag_z_raw;

  bool bmp_ok;
  float pressure_pa;
  float altitude_m;
  float bmp_temp_c;
};

struct sensor_core
{
  int i2c_fd;
  int bus;
  uint32_t i2c_freq_hz;
  uint64_t start_ms;
  uint64_t last_mag_reinit_ms;

  struct mpu6050_dev mpu;
  struct bmp180_dev bmp;

  enum mag_kind_e mag_kind;
  uint8_t mag_addr;
  struct mag_qmc5883l_dev qmc5883l;
  struct mag_hmc5883l_dev hmc5883l;
  struct mag_qmc5883p_dev qmc5883p;
};

int core_init(struct sensor_core *core, int bus);
void core_deinit(struct sensor_core *core);
int core_read_snapshot(struct sensor_core *core, struct sensor_snapshot *snap);
const char *core_mag_kind_str(enum mag_kind_e kind);

#endif
