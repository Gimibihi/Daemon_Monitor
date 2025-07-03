#include "EthData.h"
#ifndef UTILS_H
#define UTILS_H

#define BD_NO_CHDIR 01          /* Don't chdir ("/") */
#define BD_NO_CLOSE_FILES 02    /* Don't close all open files */
#define BD_NO_REOPEN_STD_FDS 04 /* Don't reopen stdin, stdout, and stderr \
                                   to /dev/null */
#define BD_NO_UMASK0 010        /* Don't do a umask(0) */
#define BD_MAX_CLOSE 8192       /* Max file descriptors to close if \
                                   sysconf(_SC_OPEN_MAX) is indeterminate */

int become_daemon(int flags);

long double get_uptime();

void get_interfaces(EthData **data);

void get_transfer_data(EthData *data, char *ftype);

void get_cpu_times(long long int *idle, long long int *total);

double get_cpu_util();

void write_to_file(char *msg);

#endif