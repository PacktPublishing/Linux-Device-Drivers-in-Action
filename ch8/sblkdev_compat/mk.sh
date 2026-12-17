#!/bin/sh -e
# SPDX-License-Identifier: GPL-2.0-only
# ****************************************************************************
# This program is part of the source code released for the book
# "Linux Device Drivers in Action", December 2026
# (c) Author: Kaiwan N Billimoria; Publisher: Packt
# https://github.com/PacktPublishing/Linux-Device-Drivers-in-Action
# From: Ch 8
# Brief Description: Builds the compatibility block-device module.
# LICENSE : GPL-2.0-only
# VERSION : 0.1
# For details, please refer the book, Ch 8

case "$1" in
	build)
		echo Making ...
		make -C /lib/modules/$(uname -r)/build M=$(pwd) modules
		echo Completed.
		;;
	clean)
		echo Cleaning ...
		make -C /lib/modules/$(uname -r)/build M=$(pwd) clean
		echo Completed.
		;;
	install)
		echo "Installing sblkdev (requires root)"
		make -C /lib/modules/$(uname -r)/build M=$(pwd) modules && \
		 sudo make -C /lib/modules/$(uname -r)/build M=$(pwd) modules_install
		sudo depmod
		echo Completed.
		;;
	uninstall)
		echo "Uninstalling sblkdev (requires root)"
		SBLKDEV_PATH=/lib/modules/$(uname -r)/kernel/drivers/block
		rm -f ${SBLKDEV_PATH}/sblkdev.ko
		depmod
		;;
	*)
		echo "Usage "
		echo "Compile project: "
		echo "	$0 {build | clean} "
		echo "Install module : "
		echo "	$0 {install | uninstall}"
		exit 1
esac
