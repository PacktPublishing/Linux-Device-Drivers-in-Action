// SPDX-License-Identifier: GPL-2.0-only
/*
 *****************************************************************************
 * This program is part of the source code released for the book
 * "Linux Device Drivers in Action", December 2026
 * (c) Author: Kaiwan N Billimoria; Publisher: Packt
 * https://github.com/PacktPublishing/Linux-Device-Drivers-in-Action
 * From: Ch 3
 * Brief Description: I2C driver for the ADXL345 accelerometer.
 * LICENSE : GPL-2.0-only
 * VERSION : 0.1
 */
/*
 * adxl345_i2c.c
 *
 * An I2C device driver for the well known ADXL345 3-axis digital accelerometer
 * chip. We use sysfs to expose the device's (x, y, z) axes; you'll find it
 * generates the sysfs file here:
 *  /sys/bus/i2c/devices/1-0053/adxl_axes
 * (This sysfs is when the device is connected to a BeaglePlay board via the
 * Grove connector; here, the I2C bus happens to be i2c-1 and the device
 * address is 0x53 (hence the 1-0053 in the sysfs path); this
 * could change of course...).
 * NOTE: upstream: a device like this would go into IIO (and use it's framework,
 * not sysfs directly).
 *
 * ADXL345 Datasheet PDF:
 * https://www.analog.com/media/en/technical-documentation/data-sheets/adxl345.pdf
 *
 * For details, please refer the book, Ch 3
 *
 * TODO:
 * [ ] Interrupt handling: INT1, INT2
 *
 */
#define pr_fmt(fmt) "%s:%s(): " fmt, KBUILD_MODNAME, __func__

#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/version.h>
#include <linux/device.h>
#include <linux/sysfs.h>
#include <linux/i2c.h>

// See Datasheet 'REGISTER MAP', pg 23
/* ADXL345 Register Map */
#define ADXL345_REG_DEVID       0x00
#define ADXL345_REG_POWER_CTL   0x2D
#define ADXL345_REG_DATA_FORMAT 0x31
#define ADXL345_REG_DATAX0      0x32	// Start of data registers

/* ADXL345 constants */
#define ADXL345_DEVID_VAL       0xE5
#define ADXL345_POWER_STANDBY   0x00	// Measure bit clear: standby, low power
#define ADXL345_POWER_MEASURE   0x08	// Bit 3 high to start measurement
/* We could also add the 'data format' as 2g/4g/8g/16g; it defaults to 2g,
 * for simplicity, we leave it as such..
 */
struct my_adxl345_data {
	struct i2c_client *client;
};

/* Read all 3 axes */
static int adxl345_read_axes(struct my_adxl345_data *data, s16 *x, s16 *y, s16 *z)
{
	struct i2c_client *client = data->client;
	u8 reg_addr = ADXL345_REG_DATAX0;
	u8 buf[6];  // dest buffer
	struct i2c_msg msgs[2];
	int ret;

	/*
	 * I2C read:
	 * 1. Write register address to start reading from
	 * 2. Read 6 bytes from the device
	 */
	msgs[0].addr = client->addr;
	msgs[0].flags = 0;	// write
	msgs[0].len = 1;
	msgs[0].buf = &reg_addr;

	msgs[1].addr = client->addr;
	msgs[1].flags = I2C_M_RD;	// read
	msgs[1].len = sizeof(buf);	// 6 bytes (X0, X1, Y0, Y1, Z0, Z1)
	msgs[1].buf = buf;

	ret = i2c_transfer(client->adapter, msgs, 2);
	if (ret != ARRAY_SIZE(msgs)) {
		dev_err(&client->dev, "failed to read data registers\n");
		return ret < 0 ? ret : -EIO;
	}

	/* Convert 2 bytes (LSB, MSB) into signed 16-bit integer */
	*x = (s16) ((buf[1] << 8) | buf[0]);
	*y = (s16) ((buf[3] << 8) | buf[2]);
	*z = (s16) ((buf[5] << 8) | buf[4]);

	return 0;
}

/*
 * Sysfs 'show' function.
 * Called back when you run 'cat /sys/bus/i2c/devices/1-0053/adxl_axes'
 */
static ssize_t adxl_axes_show(struct device *dev, struct device_attribute *attr,
				char *buf)
{
	struct my_adxl345_data *data = dev_get_drvdata(dev);
	int ret;
	s16 x = 0, y = 0, z = 0;

	// Refresh data from sensor
	ret = adxl345_read_axes(data, &x, &y, &z);
	if (ret < 0)
		return ret;

	// Format the output string being sent to the userspace reader
	return sysfs_emit(buf, "X: %d, Y: %d, Z: %d\n", x, y, z);
}

static DEVICE_ATTR_RO(adxl_axes);
/*
 * In production for security, use:
 *  static DEVICE_ATTR_ADMIN_RO(adxl_axes);
 * results in a mode of 0400 on the adxl_axes file.
 */

/*
 * Attribute groups: have the driver core own our sysfs attributes (struct
 * device_driver.dev_groups. Requires Linux >= 5.4).
 * It creates them only after probe() succeeds, and even removes them
 * - waiting for any ongoing show() callback to finish - before calling remove().
 * So with this modern approach, we don't even need to manually call
 * device_create_file() / device_remove_file(), no error paths!
 * The ATTRIBUTE_GROUPS(adxl345) macro sets up an attribute_group structure and
 * expects 'adxl345_attrs'; it generates 'adxl345_group' and the NULL-terminated
 * 'adxl345_groups[]'.
 * The driver_info.dev_groups member is set to this attribute group.
 * Lookup include/linux/sysfs.h:struct attribute_group (and it's comments) for
 * details.
 */
static struct attribute *adxl345_attrs[] = {
	&dev_attr_adxl_axes.attr,
	NULL
};
ATTRIBUTE_GROUPS(adxl345);

/* The probe method of our driver */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 3, 0)
static int adxl345_probe(struct i2c_client *client)
#else
static int adxl345_probe(struct i2c_client *client, const struct i2c_device_id *id)
#endif
{
	/*
	 * first param: struct <foo>_client *client
	 * the specialized structure for this kernel framework (eg. i2c, spi, usb,
	 * pci, platform, etc); we often/usually extract the 'device' pointer from it..
	 */
	struct device *dev = &client->dev;
	struct my_adxl345_data *data;
	int devid, ret;

	dev_dbg(dev, "in probe!\n");
	/*
	 * Your work in the probe() routine:
	 * 1. Initialize the device
	 * 2. Prepare driver work: allocate a structure for a suitable
	 *    framework, allocate memory, map I/O memory, register interrupts...
	 * 3. When everything is ready, register the new device to the framework
	 */
	data = devm_kzalloc(dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	data->client = client;
	i2c_set_clientdata(client, data);

	/*
	 * Verify Device ID. Note that the error case can trigger if you have a
	 * clone of this chip.. you could decide to just warn here, but it's
	 * risky...if we just warn and continue, we make writes to whatever
	 * chip happens to be at it's address (0x53)!
	 */
	devid = i2c_smbus_read_byte_data(client, ADXL345_REG_DEVID);
	if (devid != ADXL345_DEVID_VAL)
		return dev_err_probe(dev, devid, "Unknown Device ID: 0x%02x\n", -ENODEV);

	/*
	 * Enable Measurement Mode
	 * Must write the ADXL345_POWER_MEASURE value to register 0x2D (POWER_CTL).
	 *
	 * Configure in standby, then start measuring (the same pattern mainline
	 * adxl345_core uses around config changes). The chip may still be in
	 * measurement mode from a previous boot, as it has no soft reset.
	 */
	ret = i2c_smbus_write_byte_data(client, ADXL345_REG_POWER_CTL,
					ADXL345_POWER_STANDBY);
	if (ret < 0)
		return dev_err_probe(dev, ret, "Failed to enter standby\n");

	ret = i2c_smbus_write_byte_data(client, ADXL345_REG_POWER_CTL, ADXL345_POWER_MEASURE);
	if (ret < 0)
		return dev_err_probe(dev, ret, "Failed to enable measurement mode\n");

	dev_info(dev, "ADXL345 initialized\n"); // avoid in production

	return 0;
	/*
	 * sysfs attributes are created by the driver core (dev_groups) after
	 * we return 0
	 */
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 1, 0)
static void adxl345_remove(struct i2c_client *client)
#else
static int adxl345_remove(struct i2c_client *client)
#endif
{
	/*
	 * Our sysfs attributes (dev_groups) are already gone by now: the driver
	 * core removes them before invoking remove(), so no show() can race with
	 * us powering the sensor down.
	 * Put sensor back to standby (optional); nothing useful to do on failure.
	 */
	i2c_smbus_write_byte_data(client, ADXL345_REG_POWER_CTL, ADXL345_POWER_STANDBY);
	dev_dbg(&client->dev, "removed\n");

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
	return 0;
#endif
}

/*------- Matching the driver to the device ------------------
 * I2C bus (internally via it's match func i2c_device_match())
 * The driver, on init, registers with the appropriate bus driver
 * (for the bus it's on). This has the bus driver run a 'matching loop'..
 * The possible method for the match are:
 *  by DT 'compatible' property : for devices on the Device Tree
 *  by ACPI ID : for devices on ACPI tables (x86)
 *  by I2C ID.
 * I2C never matches on .driver.name, unlike platform and SPI buses.
 */

/* By DT 'compatible' property : for devices on the Device Tree
 *                                 (ARM32, Aarch64, PPC, etc)
 */
static const struct of_device_id adxl345_of_match[] = {
	/*
	 * ARM/RiscV/PPC/etc: matching by DT 'compatible' property
	 * 'compatible' property: one or more strings that define the specific
	 * programming model for the device. This list of strings should be used
	 * by a client program for device driver selection. The property value
	 * consists of a concatenated list of null terminated strings,
	 * from most specific to most general.
	 */
	{ .compatible = "custom,adxl345" },
	{ }
};

MODULE_DEVICE_TABLE(of, adxl345_of_match);

/*
 * The <foo>_driver structure:
 * where <foo> is typically one of:
 *  acpi_button, cnic, cpufreq, gameport, hid, i2c, ide_pci, ipmi, mbus, mmc,
 *  pci, platform, pnp, scsi, sdio, serio, spi, tty, usb, usb_serial, vme
 */
static struct i2c_driver adxl345_driver = {
	.driver = {
		.name = "custom,adxl345",
		/* driver name; I2C bus does NOT use it for matching purposes.
		 * It can be used to manually bind/unbind devices (via sysfs as root)
		 * (FYI, platform and SPI do fallback to using the device name against
		 * driver.name for matching when there's no id_table.)
		 */
		.of_match_table = adxl345_of_match,
		.dev_groups = adxl345_groups,
		/* the dev_groups is kinda like devres (or C++ RAII) for sysfs files!
		 * the driver core auto-creates them after probe returns 0, and will
		 * take care of removing them before the remove() runs.
		 */
		},
	.probe = adxl345_probe,	// invoked on driver/device bind
	.remove = adxl345_remove,	// optional; invoked on driver/device detach
};

/*
 * Init and Cleanup ::
 * Instead of manually specifying the init and cleanup handlers in the
 * 'usual' manner, a lot of boilerplate is avoided (when nothing special is
 * required in the init and cleanup code paths) by using the
 *
 * module_foo_driver() macro;
 *
 * where <foo-bus> is typically one of:
 *  acpi_button, cnic, cpufreq, gameport, hid, i2c, ide_pci, ipmi, mbus, mmc,
 *  pci, platform, pnp, scsi, sdio, serio, spi, tty, usb, usb_serial, vme
 * There are several foo_register_driver() APIs; see a list (for 5.4.0) here:
 *  https://gist.github.com/kaiwan/04cfaca711aed9e59282601fafd8aa24
 *
 * This internally invokes the registration of this cient driver with the
 * 'foo' bus driver!
 */
module_i2c_driver(adxl345_driver);

MODULE_AUTHOR("Kaiwan N Billimoria");
MODULE_DESCRIPTION("I2C driver for the ADXL345 3-axis digital accelerometer");
MODULE_LICENSE("GPL v2");
