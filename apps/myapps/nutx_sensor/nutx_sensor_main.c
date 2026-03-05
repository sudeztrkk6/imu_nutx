#include <nuttx/config.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "core.h"
#include "port_nuttx.h"

static void print_usage(const char *progname)
{
  printf("Usage: %s [-b <bus>] [-r <hz>]\n", progname);
  printf("  -b <bus>  I2C bus number (default: 0 -> /dev/i2c0)\n");
  printf("  -r <hz>   Output rate in Hz (default: 2)\n");
}

int nutx_sensor_main(int argc, char *argv[])
{
  int bus = 0;
  int rate_hz = 2;
  int period_ms = 500;
  int opt;
  struct sensor_core core;

  while ((opt = getopt(argc, argv, "b:r:h")) != -1)
    {
      switch (opt)
        {
          case 'b':
            bus = atoi(optarg);
            break;
          case 'r':
            rate_hz = atoi(optarg);
            break;
          case 'h':
          default:
            print_usage(argv[0]);
            return (opt == 'h') ? 0 : 1;
        }
    }

  if (bus < 0)
    {
      printf("Invalid bus: %d\n", bus);
      return 1;
    }

  if (rate_hz <= 0)
    {
      rate_hz = 2;
    }

  period_ms = 1000 / rate_hz;
  if (period_ms < 1)
    {
      period_ms = 1;
    }

  if (core_init(&core, bus) < 0)
    {
      return 1;
    }

  printf("[nutx_sensor] running at %d Hz, period=%d ms\n", rate_hz, period_ms);

  while (true)
    {
      struct sensor_snapshot snap;
      core_read_snapshot(&core, &snap);

      printf("----------------------------------------------------\n");
      printf("[TIME] %llu ms\n", (unsigned long long)snap.t_ms);

      if (snap.imu_ok)
        {
          printf("[MPU6050][ACC] x=%.3f g y=%.3f g z=%.3f g\n",
                 snap.imu.ax_g, snap.imu.ay_g, snap.imu.az_g);
          printf("[MPU6050][GYR] x=%.2f dps y=%.2f dps z=%.2f dps\n",
                 snap.imu.gx_dps, snap.imu.gy_dps, snap.imu.gz_dps);
          printf("[MPU6050][TMP] %.2f C\n", snap.imu.temp_c);
        }
      else
        {
          printf("[MPU6050] read failed\n");
        }

      if (snap.mag_ok)
        {
          printf("[MAG:%s][0x%02X] x=%.0f y=%.0f z=%.0f raw\n",
                 core_mag_kind_str(snap.mag_kind),
                 snap.mag_addr,
                 snap.mag_x_raw,
                 snap.mag_y_raw,
                 snap.mag_z_raw);
        }
      else
        {
          printf("[MAG] read failed (reinit every 1s)\n");
        }

      if (snap.bmp_ok)
        {
          printf("[BMP180][PRESSURE] %.2f Pa\n", snap.pressure_pa);
          printf("[BMP180][ALTITUDE] %.2f m\n", snap.altitude_m);
          printf("[BMP180][TEMP] %.2f C\n", snap.bmp_temp_c);
        }
      else
        {
          printf("[BMP180] read failed\n");
        }

      port_delay_ms((uint32_t)period_ms);
    }

  core_deinit(&core);
  return 0;
}
