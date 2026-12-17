#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# ****************************************************************************
# This program is part of the source code released for the book
# "Linux Device Drivers in Action", December 2026
# (c) Author: Kaiwan N Billimoria; Publisher: Packt
# https://github.com/PacktPublishing/Linux-Device-Drivers-in-Action
# From: Ch 8
# Brief Description: Exercises the simple block-device driver.
# LICENSE : GPL-2.0-only
# VERSION : 0.1
# For details, please refer the book, Ch 8
# simple test script for sbd driver
# kaiwan n bill, kaiwanTECH

# Turn on Bash 'strict mode'!
# ref: http://redsymbol.net/articles/unofficial-bash-strict-mode/
set -euo pipefail

# runcmd
# Parameters
#   $1 ... : params are the command to run
# Show the command, then run it exactly as given: no re-parsing
runcmd()
{
[[ $# -eq 0 ]] && return
printf '+'; printf ' %q' "$@"; echo	# show the exact words that will run
"$@"
}


name=$(basename $0)
DISK=sblkdev1
MOUNTPT=$(findmnt -n -o TARGET --source /dev/sblkdev1 || true)
#MOUNTPT=$(mount |grep ${DISK}|awk '{print $3}' || true)
if [ -z "${MOUNTPT}" ]; then
	echo "${name}: disk ${DISK} not mounted?
Tip: run the loadblk.sh script first..."
	exit 1
fi
if [ ! -d ${MOUNTPT} ]; then
	echo "${name}: mount point ${MOUNTPT} invalid?
Tip: run the loadblk.sh script first..."
	exit 1
fi
sudo dmesg -C
df -h|grep ${DISK}

runcmd sudo dd if=/dev/urandom of=${MOUNTPT}/t1 bs=512 count=3
runcmd sudo dd if=/dev/urandom of=${MOUNTPT}/t2 bs=2k count=1
runcmd sudo dd if=/dev/urandom of=${MOUNTPT}/t3 bs=4k count=1

runcmd sleep 3 ; sync

ls -la ${MOUNTPT}
df -h|grep ${DISK}
exit 0
