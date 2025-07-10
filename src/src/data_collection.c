#include <assert.h>
#include <sys/sysinfo.h>
#include <math.h>
#include <sys/stat.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libubus.h>
#include <libubox/blobmsg_json.h>

#include "../utils/logm.h"
#include "eth_data.h"
#include "../utils/utils.h"
#include "data_collection.h"

enum {
    INFO_UPTIME,
    INFO_MEMORY,
    __INFO_MAX
};

static const struct blobmsg_policy info_policy[__INFO_MAX] = {
    [INFO_UPTIME] = { .name = "uptime", .type = BLOBMSG_TYPE_DOUBLE},
    [INFO_MEMORY] = { .name = "memory", .type = BLOBMSG_TYPE_TABLE},
};

enum {
    INFO_TOTAL_MEM,
    INFO_FREE_MEM,
    __MEM_MAX
};

static const struct blobmsg_policy mem_policy[__MEM_MAX] = {
    [INFO_TOTAL_MEM] = { .name = "total", .type = BLOBMSG_TYPE_INT64},
    [INFO_FREE_MEM] = { .name = "free", .type = BLOBMSG_TYPE_INT64},
};

/// @brief Method for retrieving the all cpu times 
/// @param idle return value of how much the cpu was idle 
/// @param total return value of how much time in total the cpu had
static void get_cpu_times(long long int *idle, long long int *total)
{
    char buffer[256];

    FILE *fl = fopen("/proc/stat", "r");
    if (fl == NULL)
    {
        log_errorM("Failed to open - /proc/stat in read mode");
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
static double get_cpu_util()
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

static void parse_system_data(struct ubus_request *req, int type, struct blob_attr *msg){
   
    struct blob_attr *tb[__INFO_MAX];
    Storage *data = req->priv;

    if(!msg){
        log_infoM("No UBUS data received");
        return;
    }

    blobmsg_parse(info_policy, __INFO_MAX, tb, blob_data(msg), blob_len(msg));

    if(tb[INFO_UPTIME])
        data->Uptime = blobmsg_get_double(tb[INFO_UPTIME]);

    if(tb[INFO_MEMORY]){
        struct blob_attr *mb[__MEM_MAX];
        blobmsg_parse(mem_policy, __MEM_MAX, mb, blobmsg_data(tb[INFO_MEMORY]), blobmsg_len(tb[INFO_MEMORY]));

        if(mb[INFO_TOTAL_MEM])
            data->TotalRam = blobmsg_get_u32(mb[INFO_TOTAL_MEM]);
        if(mb[INFO_FREE_MEM])
            data->FreeRam = blobmsg_get_u32(mb[INFO_FREE_MEM]);
    }
}

void collect_data(Storage *data, struct ubus_context *ctx){
  
    EthData *ethData = NULL;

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

static void ubus_retrieve_system_data(Storage * data, struct ubus_context *ctx){

     u_int32_t id;

    ctx = ubus_connect(NULL);
    if(!ctx){
        log_errorM("Could not connect to UBUS");
        return;
    }

    if(ubus_lookup_id(ctx, "system", &id) != UBUS_STATUS_OK){
        ubus_free(ctx);
        log_errorM("Could not find \"system\" in UBUS");
        return;
    }

    if(ubus_invoke(ctx, id, "info", NULL, parse_system_data, data, 3000) != UBUS_STATUS_OK){
        ubus_free(ctx);
        log_errorM("Could not call method \"info\" in UBUS");
        return;
    }
    ubus_free(ctx);
}