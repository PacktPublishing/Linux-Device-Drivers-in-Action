// SPDX-License-Identifier: GPL-2.0-only
/*
 *****************************************************************************
 * This program is part of the source code released for the book
 * "Linux Device Drivers in Action", December 2026
 * (c) Author: Kaiwan N Billimoria; Publisher: Packt
 * https://github.com/PacktPublishing/Linux-Device-Drivers-in-Action
 * From: Ch 8
 * Brief Description: Shared declarations for the simple block device.
 * LICENSE : GPL-2.0-only
 * VERSION : 0.1
 * For details, please refer the book, Ch 8
 */
#ifndef __LDDIA_DEVICE_H__
#define __LDDIA_DEVICE_H__

#include <linux/module.h>
#include <linux/blk_types.h>
#include <linux/blkdev.h>
#include <linux/device.h>
#include <linux/blk-mq.h>
#include <linux/list.h>
#include "../../convenient.h"	/* PRINT_CTX() */

struct sblkdev_device {
	struct list_head link;
	sector_t capacity;		/* Device size in sectors */
	u8 *data;			/* The 'disk' data in virtual memory */
	struct blk_mq_tag_set tag_set;
	struct gendisk *disk;
};

struct sblkdev_device *sblkdev_add(int major, int minor, const char *name,
				  sector_t capacity);
void sblkdev_remove(struct sblkdev_device *dev);
#endif   /* #ifndef __LDDIA_DEVICE_H__ */
