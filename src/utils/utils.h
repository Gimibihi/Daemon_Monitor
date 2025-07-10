#include "../src/eth_data.h"
#include <stdint.h>
#ifndef UTILS_H
#define UTILS_H

#define BD_NO_CHDIR 01          /* Don't chdir ("/") */
#define BD_NO_CLOSE_FILES 02    /* Don't close all open files */
#define BD_NO_REOPEN_STD_FDS 04 /* Don't reopen stdin, stdout, and stderr \
                                   to /dev/null */
#define BD_NO_UMASK0 010        /* Don't do a umask(0) */
#define BD_MAX_CLOSE 8192       /* Max file descriptors to close if \
                                   sysconf(_SC_OPEN_MAX) is indeterminate */


                                   /// @brief Local storage of all the data about device
typedef struct Storage
{
    uint32_t TotalRam;
    uint32_t FreeRam;
    long double Uptime;
    double CPUtil;
    EthData *Interfaces;
} Storage;

char *format_data_json(Storage data);

/// @brief Method for creating a daemon process using double fork
/// @param flags Flags for the daemon
/// @return 0 if success -1 if failed
int become_daemon(int flags);

/// @brief Method for logging recieved messages to file
/// @param msg data of the recieved message
void write_to_file(char *msg);

#endif