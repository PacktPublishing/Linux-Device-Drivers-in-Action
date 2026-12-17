#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# ****************************************************************************
# This program is part of the source code released for the book
# "Linux Device Drivers in Action", December 2026
# (c) Author: Kaiwan N Billimoria; Publisher: Packt
# https://github.com/PacktPublishing/Linux-Device-Drivers-in-Action
# From: Ch 2
# Brief Description: Generates or installs a live device-tree source overlay.
# LICENSE : GPL-2.0-only
# VERSION : 0.1
#
# For details, please refer the book, Ch 2

set -euo pipefail
name=$(basename $0)

which dtc >/dev/null 2>&1 || {
  echo "${name}: dtc not installed? Aborting..." ; exit 1
}
[[ ! -d /proc/device-tree ]] && {
  echo "${name}: /proc/device-tree not present? Ensure you're running this on a target that using a DT. Aborting..."
  exit 1
}
echo "dtc -I fs -@ -O dts /proc/device-tree -o /tmp/live.dts 2>/dev/null"
dtc -I fs -@ -O dts /proc/device-tree -o /tmp/live.dts 2>/dev/null
