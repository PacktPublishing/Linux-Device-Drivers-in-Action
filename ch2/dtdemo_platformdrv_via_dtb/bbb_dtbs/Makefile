# SPDX-License-Identifier: GPL-2.0-only
# ****************************************************************************
# This program is part of the source code released for the book
# "Linux Device Drivers in Action", December 2026
# (c) Author: Kaiwan N Billimoria; Publisher: Packt
# https://github.com/PacktPublishing/Linux-Device-Drivers-in-Action
# From: Ch 2
# Brief Description: Builds the BeagleBone Black device-tree overlay.
# LICENSE : GPL-2.0-only
# VERSION : 0.3
# For details, please refer the book, Ch 2
# Makefile
# PARTICULAR to the BBB board running the $KVER kernel
# Update.edit to suit your env
KVER := 6.18.39-bone44

all: dtbs
dtbs: dtdemo_bbb.dtso
	dtc -@ -I dts ./dtdemo_bbb.dtso -O dtb -o BBB-DTDEMO.dtbo
install:
	make
	sudo cp BBB-DTDEMO.dtbo /boot/dtbs/${KVER}/overlays/
	@echo "BBB-DTDEMO.dtbo copied into /boot/dtbs/${KVER}/overlays/"
	@echo "You must now edit /boot/uEnv.txt to add the overlay (if not already done)"
	@echo "AFter that: sync ; sudo reboot (and then test)"
clean:
	rm -f BBB-DTDEMO.dtbo
