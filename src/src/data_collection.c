#include <assert.h>
#include <sys/sysinfo.h>
#include <math.h>
#include <sys/stat.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eth_data.h"
#include "../utils/utils.h"
#include "data_collection.h"

void collect_data(Storage *data){
    
    EthData *ethData = NULL;
    struct sysinfo sinfo;   

    sysinfo(&sinfo);
    (*data).TotalRam = sinfo.totalram;
    (*data).FreeRam = sinfo.freeram;
    (*data).Uptime = get_uptime();
    (*data).CPUtil = round(get_cpu_util() * 10.0) / 10.0;
    get_interfaces(&ethData);
    EthData *tmp = ethData;
    while (tmp != NULL)
    {
        get_transfer_data(tmp, "rx_bytes");
        get_transfer_data(tmp, "tx_bytes");
        next(&tmp);
    }
    (*data).Interfaces = ethData;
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