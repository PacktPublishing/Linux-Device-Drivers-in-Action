# SPDX-License-Identifier: GPL-2.0-only
# ****************************************************************************
# This program is part of the source code released for the book
# "Linux Device Drivers in Action", December 2026
# (c) Author: Kaiwan N Billimoria; Publisher: Packt
# https://github.com/PacktPublishing/Linux-Device-Drivers-in-Action
# From: Ch 7
# Brief Description: Builds the file I/O tracing example.
# LICENSE : GPL-2.0-only
# VERSION : 0.3
# For details, please refer the book, Ch 7
# Makefile
all: file_io_test

file_io_test: file_io_test.c
	gcc -o file_io_test file_io_test.c -Wall -O2
clean:
	rm -f file_io_test