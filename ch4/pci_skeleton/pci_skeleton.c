// SPDX-License-Identifier: GPL-2.0-only
/*
 *****************************************************************************
 * This program is part of the source code released for the book
 * "Linux Device Drivers in Action", December 2026
 * (c) Author: Kaiwan N Billimoria; Publisher: Packt
 * https://github.com/PacktPublishing/Linux-Device-Drivers-in-Action
 * From: Ch 4
 * Brief Description: Skeleton Linux PCI driver.
 * LICENSE : GPL-2.0-only
 * VERSION : 0.1
 */
/*
 * ch9/pci-skel/Makefile
 * ***************************************************************
 * This program is part of the source code released for the book
 *  "Learn Linux Device Drivers"
 *  (c) Author: Kaiwan N Billimoria
 *  Publisher:  Packt
 *  GitHub repository:
 *  https://github.com/PacktPublishing/Learn-Linux-Device-Drivers
 *
 * From: Ch 9 : Writing a skeleton PCIe Driver
 ***************************************************************
 * Brief Description:
 * A very simple 'template' of sorts for a 'skeleton' PCIe device driver.
 * Do take the time and trouble to study it via the book's Ch 4.
 *
 * This driver uses the kernel's devres facilities - it's as resource-managed
 * as possible - the modern recommended approach! All resources are acquired via
 * devm_*() or pcim_*() APIs, thus the kernel auto-releases them on probe
 * failing or driver detach (rmmod). This also gives us the benefit of avoiding
 * the acceptable-but-error-prone 'goto' approach to error handling.
 *
 * We attempt to also show how to trivially use the PCI MSI-X interrupts model.
 * This module has been tested on x86_64, 6.18.33 Linux kernel.
 *
 * For details, please refer the book, Ch 4
 */
#define pr_fmt(fmt) "%s:%s(): " fmt, KBUILD_MODNAME, __func__

#include <linux/init.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/interrupt.h>

MODULE_AUTHOR("Kaiwan N Billimoria");
MODULE_DESCRIPTION("a simple template for a PCIe device driver on Linux 6.18");
MODULE_LICENSE("GPL");
MODULE_VERSION("0.3");

// Replace with your device's actual IDs
#define MY_VENDOR_ID	0x1234
#define MY_DEVICE_ID	0x5678
#define MEMORY_BAR		0
#define NUM_MSIX_VECTORS	1	// request just one MSI-X vector for now

struct pci_skeleton_dev {
	void __iomem *bar_addr;
	resource_size_t bar_len;
	struct pci_dev *pdev;
	//struct msix_entry msix_entries[NUM_MSIX_VECTORS];
	int irq;	// Linux IRQ# that MSI-X vector 0 maps to
};

/*
 *Interrupt handler; hardirq - runs with ALL interrupts disabled on local core
 * and this IRQ masked on all other cores! Be fast!
 */
static irqreturn_t pci_skeleton_irq_handler(int irq, void *dev_id)
{
	const struct pci_skeleton_dev *dev = dev_id;
	/* We know that this line (above) results in a compiler warning:
	 * 'warning: unused variable ‘dev’ ...'
	 * We still keep the line for illustrative purposes..
	 */

	dev_info_ratelimited(&dev->pdev->dev, "IRQ %d triggered\n", irq);

	// ACK or clear interrupt on the device if necessary here

	return IRQ_HANDLED;
}

/*
 * The probe method! This being invoked - by the PCI bus driver - implies a new
 * PCI device has been inserted/discovered.
 *
 * @pdev: ptr to the PCI[e] device structure
 * @ent : ptr to the pci_device_id structure, in effect, the entry in the PCI
 *        device ID table that matched!
 */
static int pci_skeleton_probe(struct pci_dev *pdev, const struct pci_device_id *ent)
{
	struct pci_skeleton_dev *dev;
	int err;

	dev_info(&pdev->dev, "probe() called for device %04x:%04x\n",
		pdev->vendor, pdev->device);

	/*
	 * Managed pci device; thus MSI-X vectors allocated are auto-freed
	 * as well!
	 */
	err = pcim_enable_device(pdev);
	if (err)
		/* Tip: in probe() error code paths, pl use the dev_err_probe();
		 * it has benefits, as explained in the text
		 */
		return dev_err_probe(&pdev->dev, err,
				"failed to enable the pci device\n");

	/* pcim_iomap_region() (below) will map any I/O port BAR too; this
	 * driver assumes the BAR is MMIO (readl()/writel()), so we should
	 * verify that
	 */
	if (!(pci_resource_flags(pdev, MEMORY_BAR) & IORESOURCE_MEM))
		return dev_err_probe(&pdev->dev, -ENODEV,
				"BAR%d isn't a memory BAR\n", MEMORY_BAR);

	dev = devm_kzalloc(&pdev->dev, sizeof(*dev), GFP_KERNEL);
	if (!dev)
		return -ENOMEM;

	dev->pdev = pdev;
	pci_set_drvdata(pdev, dev);

	/* Request and ioremap the BAR in one shot; as it's resource-managed,
	 * both get undone automatically.
	 * Careful: pcim_iomap_region() returns an ERR_PTR on failure, not NULL
	 */
	dev->bar_addr = pcim_iomap_region(pdev, MEMORY_BAR, KBUILD_MODNAME);
	if (IS_ERR(dev->bar_addr))
		return dev_err_probe(&pdev->dev, PTR_ERR(dev->bar_addr),
				     "request+map of BAR%d failed\n", MEMORY_BAR);
	dev->bar_len = pci_resource_len(pdev, MEMORY_BAR);

	/* Bus mastering is required for MSI[-X] (they're memory writes) and DMA.
	 * If the device does DMA, set its DMA mask here via the
	 * dma_set_mask_and_coherent(); lets ignore these aspects now; the next
	 * chapter will delve into DMA...
	 */
	pci_set_master(pdev);

	/* Interrupts: setup MSI-X */
	err = pci_alloc_irq_vectors(pdev, NUM_MSIX_VECTORS,
					NUM_MSIX_VECTORS, PCI_IRQ_MSIX);
	if (err < 0)
		return dev_err_probe(&pdev->dev, err,
				"allocating %d MSI-X vector(s) failed\n",
				NUM_MSIX_VECTORS);

	dev->irq = pci_irq_vector(pdev, 0);
	if (dev->irq < 0)
		return dev_err_probe(&pdev->dev, dev->irq,
				"no IRQ for MSI-X vector 0\n");

	/* The IRQ is named after the device's BDF, so that multiple cards can
	 * be told apart in /proc/interrupts. On failure, devm_request_irq()
	 * itself internally logs the error (via dev_err_probe()), so we just
	 * return.
	 */
	err = devm_request_irq(&pdev->dev, dev->irq, pci_skeleton_irq_handler, 0,
			       pci_name(pdev), dev);
	if (err)
		return err;

	dev_info(&pdev->dev,
		"initialized: BAR%d (len %pa) mapped, %s vector 0 = IRQ %d\n",
		 MEMORY_BAR, &dev->bar_len, pdev->msix_enabled ? "MSI-X" : "MSI",
		dev->irq);

	return 0;
}

/*
 * As we employ resource-managed APIs everywhere, there's really nothing to fo
 * in the remove
 */
static void pci_skeleton_remove(struct pci_dev *pdev)
{
	dev_info(&pdev->dev, "in remove\n");
}

/*
 * The Device Tree (DT) is _the_ way to populate the board hardware description.
 * However, and typically, discoverable buses and the devices on them - like PCI
 * and USB - are not specified via the DT (as they have mechanisms for
 * auto-discovery and enumeration; PCI devices have a DCS header with all
 * required info that drivers can retrieve, USB has self-enumeration
 * capabilities).
 * Having said that, some PCI bus controllers, like the PCIe root complex
 * itself, are described via the DT.
 */
static const struct pci_device_id pci_skeleton_ids[] = {
	{ PCI_DEVICE(MY_VENDOR_ID, MY_DEVICE_ID) },
	// Add additional VID,PID pairs of devices that this driver can drive over here ...
	{0, }
};

MODULE_DEVICE_TABLE(pci, pci_skeleton_ids);

static struct pci_driver pci_skeleton_driver = {
	.name = KBUILD_MODNAME,
	.id_table = pci_skeleton_ids,
	.probe = pci_skeleton_probe,
	.remove = pci_skeleton_remove,
};

/*
 * Guess what: we can replace all these typical lines of code – the
 * module_{init|exit}() and the pci_skeleton_{init|exit}()
 * functions – with just one line:
 */
module_pci_driver(pci_skeleton_driver);

