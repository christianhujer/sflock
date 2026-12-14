/* Copyright (C) 2015-2026 Christian Hujer.
 * All rights reserved.
 * Licensed under GPLv3.
 * See file LICENSE in the root directory of this project.
 */

#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/file.h>
#include <err.h>
#include <stdlib.h>

static void attemptLock(const char *lockFileName)
{
    int fd = open(lockFileName, O_CREAT | O_WRONLY, 0666);
    if (fd < 0 || flock(fd, LOCK_EX))
        err(EXIT_FAILURE, "Cannot lock %s", lockFileName);
}

int main(const int argc, char *argv[])
{
    if (argc < 3)
        errx(EXIT_FAILURE, "Not enough arguments.\nUsage: %s LOCKFILENAME COMMAND [ARGS]...\n", argv[0]);
    attemptLock(argv[1]);
    argv += 2;  // Skip our own command name and LOCKFILENAME.
    execvp(argv[0], argv);
    err(EXIT_FAILURE, "Cannot execute %s", argv[0]);
}
