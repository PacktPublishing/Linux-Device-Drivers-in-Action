// SPDX-License-Identifier: GPL-2.0-only
/*
 *****************************************************************************
 * This program is part of the source code released for the book
 * "Linux Device Drivers in Action", December 2026
 * (c) Author: Kaiwan N Billimoria
 * Publisher: Packt
 * GitHub repository:
 * https://github.com/PacktPublishing/Linux-Device-Drivers-in-Action
 *
 * From: Ch 1 : The modern LDM and Writing Platform Drivers
 *****************************************************************************
 * Brief Description:
 * Simple demo platform device and associated platform driver.
 *
 * For details, please refer the book, Ch 1
 *
 * DESCRIPTION : Platform device and driver demonstration
 * LICENSE : GPL-2.0-only
 * VERSION : 0.1
 */
/*
 * platdemo.c
 *
 * Simple demo platform device and associated platform driver.
 *
 * Setup a bare-bones platform device & associated driver.
 * Platform devices get bound to their driver via the platform_match() routine;
 * it's a series of fallbacks: first, it checks the driver_override facility,
 * if NULL, then via OF (in effect, the DT; we shall cover this in detail in
 * Ch 3), then via ACPI, then via the id_table member, and if that fails, then
 * via simple name matching (a strcmp()) as the last fallback.
 *
 * In this old-style demo driver, we programatically create a simple platform
 * device and supply matching names for both the platform device and driver.
 * Thus the driver binding occurs simply on the basis of the 'name' and the
 * platform bus "binds" them, invoking the driver 'probe' routine. Conversely,
 * the 'remove' method is invoked at unload/shutdown.
 *
 * License: GPL-2.0-only
 * Kaiwan NB
 */
#define pr_fmt(fmt) "%s:%s(): " fmt, KBUILD_MODNAME, __func__

#include <linux/init.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/platform_device.h>
#include <linux/version.h>

MODULE_DESCRIPTION("Simple demo platform driver; old style, driver bind / match by name");
MODULE_AUTHOR("Kaiwan N Billimoria");
MODULE_LICENSE("GPL");

#define DRVNAME  "platdemo"
/*------------------------ Structs, prototypes, .. ------------------*/
static int platdev_probe(struct platform_device *);
#if 1
/*
 * Change the #if 1 to #if 0 to test using the wrong name in the platform
 * device.
 * We find that unless the name given here *precisely* matches the name
 * provided in the platform_driver structure, the bus core can't bind them,
 * and the probe method is never invoked...
 */
#define PLATDEV_NAME	DRVNAME
#else
#define PLATDEV_NAME	"splat"	// oops, bad name...!
#endif

/*
 * Platform data: device or 'board'-side config (typically treated as read-only)
 * that's handed to the driver
 * (The old way of passing a device's resources & config; the modern way -
 * on platforms that support it - is of course the Device Tree (ARM*, RISC-V,
 * PPC) / ACPI tables (x86).)
 */
struct platdemo_pdata {
	u32 data_xform_init;
};
/*
 * Most drivers have a "private" or "context" data structure that holds all
 * state info and gets passed around. Here's ours... the commented-out members
 * are simply suggestions...
 *  It's allocated per device, in probe(), and attached to the device via platform_set_drvdata().
 */
struct platdemo_private {
	//struct net_device *netdev; /* or whichever appropriate 'specialized' by-type structure */
	int txpktnum, rxpktnum;
	int tx_bytes, rx_bytes;
	u32 data_xform;
	//spinlock_t lock; /* these lock vars are just shown as examples */
	//struct mutex mtx;
};

/* Platform Device */
static struct platform_device *plat0;

static int platdev_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	const struct platdemo_pdata *pdata = dev_get_platdata(dev);
	/*
	 * Could have done the above directly with:
	 *  ... *priv = pdev->dev.platform_data;
	 * but using the kernel helper is recommended
	 */
	struct platdemo_private *priv;

	/*
	 * We shouldn't assume that pdata 's present; check first.
	 * Also, always treat it as read-only
	 */
	if (!pdata)
		return dev_err_probe(dev, -EINVAL, "no platform data found\n");

	priv = devm_kzalloc(dev, sizeof(struct platdemo_private), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->data_xform = pdata->data_xform_init;
	platform_set_drvdata(pdev, priv);

	dev_dbg(dev, "platform drv probe method invoked!\n\
(implies name match successful)\n\
data_xform set to %u\n", priv->data_xform);

	return 0;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 11, 0)
static int platdev_remove(struct platform_device *pdev)
#else
static void platdev_remove(struct platform_device *pdev)
#endif
{
	struct device *dev = &pdev->dev;
	/*
	 * Again, interesting: using the dev_get_platdata() can result in a
	 * subtle bug (as it retrieves the core's pdata copy, not the driver's
	 * current one!). Moral: _always_ use the bus-specific getter/setter
	 * routines!
	 */
	//struct platdemo_private *priv = dev_get_platdata(dev);
	struct platdemo_private *priv = platform_get_drvdata(pdev);

	dev_dbg(dev, "remove method invoked\n data_xform=%u\n", priv->data_xform);

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 11, 0)
	return 0;
#endif
}

/* Platform Driver */
static struct platform_driver platdrv = {
	.probe	= platdev_probe,
	.remove = platdev_remove,
	.driver = {
#if 1		/*
		 * Change the #if 1 to #if 0 to test using the wrong name in
		 * the platform driver.
		 * We find that unless the name given here *precisely* matches
		 * the name provided in the platform_device structure, the bus
		 * driver can't bind them, and the probe method is never
		 * invoked...
		 */
		   .name = DRVNAME,	/* IMP: matches platform device name, and
					 * thus the probe method gets invoked
					 */
#else
		   .name = DRVNAME "xyz",
#endif
	},
};

static int __init platdev_init(void)
{
	const struct platdemo_pdata pdata = {
		.data_xform_init = 100,
	};
	int ret = 0;

	pr_info("Initializing platform demo driver now...\n");

	/*
	 * Here, we're simply 'manually' adding a platform device (old-style)
	 * via the platform_device_register_data() API. It's a convenience helper
	 * that allocates, populates (with provided platform data, the fourth
	 * parameter) and registers a simple platform device.
	 * The preferred modern way for embedded is to do so via the Device Tree
	 * (DT), else via ACPI. In this (modern) approach, the DT devices are
	 * auto-generated as platform devices by the kernel at early boot.
	 */
	plat0 = platform_device_register_data(NULL, PLATDEV_NAME, 0, &pdata, sizeof(pdata));
	if (IS_ERR(plat0)) {
		ret = PTR_ERR(plat0);
		pr_warn("platform_device_register_data() failed (%d)\n", ret);
		return ret;
	}

	/*
	 * As stated: (V IMP!)
	 * - In the init code: the client driver (us) must register itself to
	 * an appropriate bus (infrastructure) as it relies upon it
	 * - When recognized as a driver capable of driving a device that’s
	 * become visible (or has already been visible), the kernel bus type
	 * 'driver' invokes the client’s driver probe() method
	 * - In probe(), it could register itself to some existing kernel
	 * framework.
	 */
	// Register with the platform bus, as we're a platform driver
	ret = platform_driver_register(&platdrv);
	if (ret) {
		pr_warn("platform_driver_register failed!\n");
		goto out_fail_pdr;
	}

	/*
	 * Successful platform_driver_register() will cause the platform bus to,
	 * as it runs its 'match dev-to-drv' loop, match this platform driver to
	 * the specified (pseudo) platform device! And thus have the registered
	 * 'probe' method to be invoked now..
	 *
	 * $ cat /sys/devices/platform/platdemo.0/driver_override
	 * (null)
	 * $ cat /sys/devices/platform/platdemo.0/modalias
	 * platform:platdemo
	 */
	pr_info("loaded\n");

	return ret;

 out_fail_pdr:
	platform_device_unregister(plat0);
	return ret;
}

static void __exit platdev_exit(void)
{
	struct device *dev = &plat0->dev;
	struct platdemo_private *priv = platform_get_drvdata(plat0);

	dev_dbg(dev, "unloading (data_xform=%u)\n", priv->data_xform);
	platform_driver_unregister(&platdrv);
	platform_device_unregister(plat0);
}

module_init(platdev_init);
module_exit(platdev_exit);
