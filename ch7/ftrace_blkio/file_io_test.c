// SPDX-License-Identifier: GPL-2.0-only
/*
 *****************************************************************************
 * This program is part of the source code released for the book
 * "Linux Device Drivers in Action", December 2026
 * (c) Author: Kaiwan N Billimoria; Publisher: Packt
 * https://github.com/PacktPublishing/Linux-Device-Drivers-in-Action
 * From: Ch 7
 * Brief Description: File I/O workload for block-I/O tracing.
 * LICENSE : GPL-2.0-only
 * VERSION : 0.1
 * For details, please refer the book, Ch 7
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

int main(int argc, char *argv[])
{
    int fd;
    char sbuf[100];
    char dbuf[] = "This is a test string to write to the TEST file\n";
    ssize_t numRead, numWrite;

/*    if (argc != 2) {
        fprintf(stderr, "Usage: %s <testfile>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
*/
    unlink("TEST"); // Remove the file if it exists
    // Create a test file with some content
    if (system("echo 'Hello, block IO world!' > TEST") < 0) { 
        perror("system");
        exit(EXIT_FAILURE);
    }
    fd = open("TEST", O_RDWR | O_APPEND);
    if (fd == -1) {
        perror("open");
        exit(EXIT_FAILURE);
    }

    numRead = read(fd, sbuf, sizeof(sbuf) - 1);
    if (numRead == -1) {
        perror("read");
        close(fd);
        exit(EXIT_FAILURE);
    }

    sbuf[numRead] = '\0'; // Null-terminate the buffer
//  printf("Read %zd bytes:\n%s\n", numRead, sbuf);

    numWrite = write(fd, dbuf, strlen(dbuf));
    if (numWrite == -1) {
        perror("write");
    }

    close(fd);
    return EXIT_SUCCESS;
}