#include "eth_data.h"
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
    long int TotalRam;
    long int FreeRam;
    long double Uptime;
    double CPUtil;
    EthData *Interfaces;
} Storage;

void collect_data(Storage *data);

char *format_data_json(Storage data);

/// @brief Method for creating a daemon process using double fork
/// @param flags Flags for the daemon
/// @return 0 if success -1 if failed
int become_daemon(int flags);

/// @brief Method for retrieving the system uptime
/// @return double long of system uptime
long double get_uptime();

/// @brief Method for retrieving ethernet interfaces
/// @param data Data structure for saving info about the ethernet interfaces
void get_interfaces(EthData **data);

/// @brief Method for retreiving amount of sent and recieved bytes for each interface
/// @param data data structure for saving info about sent and recieved bytes
/// @param ftype indicate if we want the sent or recieved to be returned
void get_transfer_data(EthData *data, char *ftype);

/// @brief Method for retrieving the all cpu times 
/// @param idle return value of how much the cpu was idle 
/// @param total return value of how much time in total the cpu had
void get_cpu_times(long long int *idle, long long int *total);

/// @brief Method for calculating cpu utilization based on its total and idel time
/// @return the calculated double value of cpu util
double get_cpu_util();

/// @brief Method for logging recieved messages to file
/// @param msg data of the recieved message
void write_to_file(char *msg);

#endif