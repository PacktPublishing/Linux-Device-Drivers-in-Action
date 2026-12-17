# SPDX-License-Identifier: GPL-2.0-only
# ****************************************************************************
# This program is part of the source code released for the book
# "Linux Device Drivers in Action", December 2026
# (c) Author: Kaiwan N Billimoria; Publisher: Packt
# https://github.com/PacktPublishing/Linux-Device-Drivers-in-Action
# From: Ch 8
# Brief Description: Builds the compatibility simple block-device module.
# LICENSE : GPL-2.0-only
# VERSION : 0.3
# For details, please refer the book, Ch 8

# Configuration and compile options for standalone module version in a separate
# file. The upstream version should contains the configuration in the Kconfig
# file, and should be free from all branches of conditional compilation.
include ${M}/Makefile-standalone

sblkdev-y := main.o device.o
obj-$(CONFIG_SBLKDEV) += sblkdev.o
ccflags-y += -DDEBUG
