# SPDX-License-Identifier: GPL-2.0-only
# ****************************************************************************
# This program is part of the source code released for the book
# "Linux Device Drivers in Action", December 2026
# (c) Author: Kaiwan N Billimoria; Publisher: Packt
# https://github.com/PacktPublishing/Linux-Device-Drivers-in-Action
# From: Ch 6
# Brief Description: Builds the GPIO pushbutton device-tree overlay.
# LICENSE : GPL-2.0-only
# VERSION : 0.3
# For details, please refer the book, Ch 6

FNAME := bbb_gpiokeys_pushbtn

all: dt
dt:
ifeq (,$(shell which dtc))
        $(error ERROR: install the DTC compiler first)
endif
	@echo "--- For BBB: compiles the Device Tree Blob (DTB) from the DTS (ARM/PPC/Risc-V/etc) ---"
	dtc -@ -I dts -O dtb -o $(FNAME).dtbo $(FNAME).dtso
	# DTBO - Device Tree Blob Overlay
install:
	@echo "--- install: copying .dtbo to /boot/dtbs/$(shell uname -r)/overlays/"
	sudo cp $(FNAME).dtbo /boot/dtbs/$(shell uname -r)/overlays/
	@echo "NOTE: BBB: you must update /boot/uEnv.txt to load this DTBO"
clean:
	rm -f $(FNAME).dtbo
