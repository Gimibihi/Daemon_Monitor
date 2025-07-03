#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>

#include <assert.h>
#include <logm.h>

#include "EthData.h"
#include "Utils.h"

/// @brief Method for creating a daemon process using double fork
/// @param flags Flags for the daemon
/// @return 0 if success -1 if failed
int become_daemon(int flags)
{
    int maxfd, fd;

    switch (fork())
    {
    case -1:
        return -1;
    case 0:
        break;
    default:
        _exit(EXIT_SUCCESS);
    }

    if (setsid() == -1)
        return -1;

    switch (fork())
    {
    case -1:
        return -1;
    case 0:
        break;
    default:
        _exit(EXIT_SUCCESS);
    }

    if (!(flags & BD_NO_UMASK0))
        umask(0);

    if (!(flags & BD_NO_CHDIR))
        chdir("/");

    if (!(flags & BD_NO_CLOSE_FILES))
    {
        maxfd = sysconf(_SC_OPEN_MAX);
        if (maxfd == -1)
            maxfd = BD_MAX_CLOSE;
        for (fd = 0; fd < maxfd; fd++)
            close(fd);
    }

    if (!(flags & BD_NO_REOPEN_STD_FDS))
    {
        close(STDIN_FILENO);

        fd = open("/dev/null", O_RDWR);
        if (fd != STDIN_FILENO)
            return -1;
        if (dup2(STDIN_FILENO, STDOUT_FILENO) != STDOUT_FILENO)
            return -2;
        if (dup2(STDIN_FILENO, STDERR_FILENO) != STDERR_FILENO)
            return -3;
    }

    return 0;
}

/// @brief Method for retrieving the system uptime
/// @return double long of system uptime
long double get_uptime()
{
    long double uptime = 0;
    char buffer[256];
    FILE *fl = NULL;
    fl = fopen("/proc/uptime", "r");
    if (fl != NULL)
    {
        if (fgets(buffer, sizeof(buffer), fl) != NULL)
        {
            char *endptr;
            char *token = strtok(buffer, " ");
            if (buffer != NULL)
            {
                uptime = strtold(token, &endptr);
                if (token == endptr)
                {
                    perror("strtold failed");
                    fclose(fl);
                    return 0;
                }
            }
        }
        fclose(fl);
    }
    return uptime;
}

/// @brief Method for retrieving ethernet interfaces
/// @param data Data structure for saving info about the ethernet interfaces
void get_interfaces(EthData **data)
{

    struct ifaddrs *addr;
    struct ifaddrs *tmpaddr;
    if (getifaddrs(&addr) == -1)
    {
        perror("getifaddrs");
        *data = NULL;
        return;
    }
    tmpaddr = addr;
    EthData *head = NULL;
    while (tmpaddr != NULL)
    {
        if (tmpaddr->ifa_addr && tmpaddr->ifa_addr->sa_family == AF_INET)
        {
            if (strcmp(tmpaddr->ifa_name, "lo") == 0)
            {
                tmpaddr = tmpaddr->ifa_next;
                continue;
            }
            EthData *tmp = NULL;
            tmp = malloc(sizeof(EthData));
            if (tmp == NULL)
            {
                perror("malloc");
                return;
            }

            strncpy(tmp->name, tmpaddr->ifa_name, sizeof(tmp->name)-1);
            struct sockaddr_in *saddr = (struct sockaddr_in *)tmpaddr->ifa_addr;
            inet_ntop(AF_INET, &saddr->sin_addr, tmp->ipAddress, sizeof(tmp->ipAddress)-1);

            struct sockaddr_in *smask = (struct sockaddr_in *)tmpaddr->ifa_netmask;
            inet_ntop(AF_INET, &smask->sin_addr, tmp->mask, sizeof(tmp->mask)-1);

            add(&head, tmp);
        }
        tmpaddr = tmpaddr->ifa_next;
    }
    freeifaddrs(addr);
    *data = head;
}

/// @brief Method for retreiving amount of sent and recieved bytes for each interface
/// @param data data structure for saving info about sent and recieved bytes
/// @param ftype indicate if we want the sent or recieved to be returned
void get_transfer_data(EthData *data, char *ftype)
{
    
    if (data != NULL)
    {
        char file[256];
        snprintf(file, sizeof(file), "/sys/class/net/%s/statistics/%s", data->name, ftype);
        FILE *fl = fopen(file, "r");
        if (fl == NULL)
        {
            perror("RX/TX Open");
            return;
        }
        char line[32];
        if (fgets(line, 20, fl) != NULL)
        {
            if (line == NULL)
            {
                perror("Empty RX/TX");
                fclose(fl);
                return;
            }
            if (strcmp(ftype, "rx_bytes") == 0)
            {
                data->downloadBytes = atol(line);
            }
            else if (strcmp(ftype, "tx_bytes") == 0)
            {
                data->uploadBytes = atol(line);
            }
        }
        fclose(fl);
    }
    return;
}

/// @brief Method for retrieving the all cpu times 
/// @param idle return value of how much the cpu was idle 
/// @param total return value of how much time in total the cpu had
void get_cpu_times(long long int *idle, long long int *total)
{
    char buffer[256];

    FILE *fl = fopen("/proc/stat", "r");
    if (fl == NULL)
    {
        perror("Failed To open");
        return;
    }
    if (fgets(buffer, sizeof(buffer), fl) != NULL)
    {
        fclose(fl);
        int long long user, nice, system, idle_t, iowait, irq, softirq, steal;

        sscanf(buffer, "cpu %lld %lld %lld %lld %lld %lld %lld %lld", &user, &nice, &system, &idle_t, &iowait, &irq, &softirq, &steal);

        *idle = idle_t + iowait;
        *total = user + nice + system + *idle + irq + softirq + steal;
    }
}

/// @brief Method for calculating cpu utilization based on its total and idel time
/// @return the calculated double value of cpu util
double get_cpu_util()
{
    long long int idle1, idle2, total1, total2;
    struct timespec remaining, requested = {0,100000000};

    get_cpu_times(&idle1, &total1);
    if(nanosleep(&requested,&remaining) == 0){
        get_cpu_times(&idle2, &total2);
        

        long long int delta_idle = idle2 - idle1;
        long long int delta_total = total2 - total1;

        if (delta_total == 0)
            return 0.0;

        return 100 * (1.0 - (double)delta_idle / delta_total);
    }
    return 0.0;
}

/// @brief Method for logging recieved messages to file
/// @param msg data of the recieved message
void write_to_file(char *msg)
{
    FILE *fl = NULL;

    fl = fopen("/tmp/tuya_action.log", "a");
    if (!fl)
    {
        perror("fopen");
        return;
    }
    strcat(msg, "\n");
    if (fputs(msg, fl) == EOF)
    {
        perror("fputs");
        fclose(fl);
        return;
    }

    if (fflush(fl) != 0)
    {
        perror("fflush");
        fclose(fl);
        return;
    }

    fclose(fl);
}