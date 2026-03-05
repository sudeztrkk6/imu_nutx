# nutx_sensor (NuttX app)

`nutx_sensor` is a NuttX `apps` application that reads:
- MPU6050 (`0x68`)
- Magnetometer with auto-detect priority:
  1. QMC5883L (`0x0D`)
  2. HMC5883L/clone (`0x1E`)
  3. QMC5883P (`0x2C`)
- BMP180 (`0x77`)

and prints labeled sensor blocks to NSH console.

## Enable in menuconfig

1. Add this app under `apps/myapps/nutx_sensor` in your NuttX apps tree.
2. Ensure this Kconfig is sourced by your custom apps menu (example):
   - `source "myapps/nutx_sensor/Kconfig"`
3. Enable:
   - `Application Configuration -> Custom Apps -> nutx_sensor sensor monitor`

## Build wiring notes

- Uses `/dev/i2cX` character driver (default bus: `/dev/i2c0`)
- Requires I2C enabled in board config.

## Run from NSH

```sh
nutx_sensor
nutx_sensor -b 1
nutx_sensor -b 0 -r 5
```

Options:
- `-b <bus>`: I2C bus number (default `0`)
- `-r <hz>`: print rate in Hz (default `2`)

## Behavior

- Prints data every `500 ms` by default.
- If a sensor read fails, prints an error line and continues.
- Magnetometer re-init is attempted once per second after read failures.
