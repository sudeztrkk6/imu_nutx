include $(APPDIR)/Make.defs

PROGNAME = nutx_sensor
PRIORITY = SCHED_PRIORITY_DEFAULT
STACKSIZE = 4096
MODULE = $(CONFIG_MYAPPS_NUTX_SENSOR)

MAINSRC = nutx_sensor_main.c
VPATH += core
VPATH += ports
VPATH += drivers

CSRCS += core.c
CSRCS += port_nuttx.c
CSRCS += i2c_helpers.c
CSRCS += mpu6050.c
CSRCS += mag_qmc5883l.c
CSRCS += mag_hmc5883l.c
CSRCS += mag_qmc5883p.c
CSRCS += bmp180.c

CFLAGS += -I$(APPDIR)/myapps/nutx_sensor
CFLAGS += -I$(APPDIR)/myapps/nutx_sensor/core
CFLAGS += -I$(APPDIR)/myapps/nutx_sensor/ports
CFLAGS += -I$(APPDIR)/myapps/nutx_sensor/drivers

include $(APPDIR)/Application.mk
