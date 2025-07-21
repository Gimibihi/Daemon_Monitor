#include <stdio.h>
#include <stdlib.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>

#include "eth_data.h"
#include "../utils/logm.h"


/// @brief method for travercing the linked list
/// @param data the list of data
void next(EthData **data)
{
    *data = (*data)->next;
}

/// @brief method for deleting the whole list once it is not needed
/// @param data the list of data
void delete_list(EthData **data)
{
    EthData *toDelete = *data;
    while (toDelete != NULL)
    {
        next(data);
        free(toDelete);
        toDelete = *data;
    }
}

/// @brief method for adding a new element to the list
/// @param list the list of data
/// @param item the item which is to be added
void add(EthData **list, EthData *item)
{

    if (item == NULL)
    {
        return;
    }
    item->next = NULL;
    if (*list == NULL)
        *list = item;
    else
    {
        EthData *tmp = *list;
        while (tmp->next != NULL)
        {
            next(&tmp);
        }
        tmp->next = item;
    }
}

/// @brief Method for retrieving ethernet interfaces
/// @param data Data structure for saving info about the ethernet interfaces
void get_interfaces(EthData **data)
{
    IFACE_STATISTICS,
    __STAT_MAX
};

static const struct blobmsg_policy interface_statistics_policy[__STAT_MAX] = {
    [IFACE_STATISTICS] = {.name = "statistics", .type = BLOBMSG_TYPE_TABLE}};

enum
{
    TX_BYTES,
    RX_BYTES,
    __MAX
};

static const struct blobmsg_policy bytes_policy[__MAX] = {
    [TX_BYTES] = {.name = "tx_bytes", .type = BLOBMSG_TYPE_INT64},
    [RX_BYTES] = {.name = "rx_bytes", .type = BLOBMSG_TYPE_INT64}};

/// @brief Fifth method
/// @param req 
/// @param type 
/// @param msg 
static void parse_transfer_data(struct ubus_request *req, int type, struct blob_attr *msg)
{
    struct blob_attr *tb[__STAT_MAX];
    struct blob_attr *mb[__MAX];
    EthData *data = (EthData *)req->priv;

    if (!msg)
    {
        log_errorM("No UBUS interface statistics data recieved");
        return;
    }
    blobmsg_parse(interface_statistics_policy, __STAT_MAX, tb, blob_data(msg), blob_len(msg));
    if (!tb[IFACE_STATISTICS])
    {
        log_errorM("Interface statistics does not exist");
        return;
    }
    blobmsg_parse(bytes_policy, __MAX, mb, blobmsg_data(tb[IFACE_STATISTICS]), blobmsg_len(tb[IFACE_STATISTICS]));
    if (mb[RX_BYTES]){
        data->downloadBytes = blobmsg_get_u64(mb[RX_BYTES]);
    }
    if (mb[TX_BYTES]){
        data->uploadBytes = blobmsg_get_u64(mb[TX_BYTES]);
    }
}
/// @brief Fourth method
/// @param data 
/// @param ctx 
/// @param dev 
static void get_transfer_data(EthData *data, struct ubus_context *ctx, char *device)
{
    u_int32_t id;
    struct blob_buf b = {};
    blob_buf_init(&b, 0);

    if (ubus_lookup_id(ctx, "network.device", &id) != UBUS_STATUS_OK)
    {
        log_errorM("Could not find \"network.device\" in UBUS");
        return;
    }
    blobmsg_add_string(&b, "name", device);
    
    if (ubus_invoke(ctx, id, "status", b.head, parse_transfer_data, data, 3000) != UBUS_STATUS_OK)
    {
        log_errorM("Could not call method \"status\" in UBUS on network device");
        return;
    }
    blob_buf_free(&b);
}

enum{
    DEVICE_INFO,
    IPV4_ADDR,
    __IFACE_ATTR_MAX
};

static const struct blobmsg_policy interface_attr_policy[__IFACE_ATTR_MAX] = {
    [DEVICE_INFO] = {.name = "device", .type = BLOBMSG_TYPE_STRING},
    [IPV4_ADDR] = {.name = "ipv4-address", .type = BLOBMSG_TYPE_ARRAY}};

enum
{
    ADDR_ADDRESS,
    ADDR_MASK,
    __ADDR_MAX
};

static const struct blobmsg_policy address_policy[__ADDR_MAX] = {
    [ADDR_ADDRESS] = {.name = "address", .type = BLOBMSG_TYPE_STRING},
    [ADDR_MASK] = {.name = "mask", .type = BLOBMSG_TYPE_INT32}};


/// @brief third method
/// @param db 
/// @param data 
static void parse_address_data(struct blob_attr *db, EthData *data)
{
    struct blob_attr *cur;
    int rem;
    blobmsg_for_each_attr(cur, db, rem)
    {
        struct blob_attr *adb[__ADDR_MAX];
        blobmsg_parse(address_policy, __ADDR_MAX, adb, blobmsg_data(cur), blobmsg_data_len(cur));

        snprintf(data->mask, sizeof(data->mask), "%d", blobmsg_get_u32(adb[ADDR_MASK]));
        strncpy(data->ipAddress, blobmsg_get_string(adb[ADDR_ADDRESS]), sizeof(data->ipAddress));
    }
}

enum
{
    IFACE_INFO,
    __IFACE_MAX
};

static const struct blobmsg_policy interface_policy[__IFACE_MAX] = {
    [IFACE_INFO] = {.name = "interface", .type = BLOBMSG_TYPE_ARRAY}};


/// @brief Second Method to get called
/// @param req 
/// @param type 
/// @param msg 
static void parse_system_data(struct ubus_request *req, int type, struct blob_attr *msg)
{
    struct blob_attr *tb[__IFACE_ATTR_MAX];
    struct cont_data *context_data = (struct cont_data *)req->priv;
    struct ubus_context *ctx = context_data->ctx;
    EthData **data = context_data->data;

    if (!msg)
    {
        log_errorM("No UBUS interface data received");
        return;
    }
    blobmsg_parse(interface_attr_policy, __IFACE_ATTR_MAX, tb, blob_data(msg), blob_len(msg));

    if (!tb[IPV4_ADDR])
    {
        log_errorM("No IP Data");
        return;
    }
    EthData *tmp = *data;
    char *dev = malloc(strlen(blobmsg_get_string(tb[DEVICE_INFO])));
    strcpy(dev,blobmsg_get_string(tb[DEVICE_INFO]));
    parse_address_data(tb[IPV4_ADDR],tmp);
    get_transfer_data(tmp, ctx, dev);
    free(dev);
}

/// @brief First method to get called
/// @param data Data block
/// @param ctx context pointer for ubus
void get_interfaces(EthData **data, struct ubus_context *ctx)
{

    u_int32_t id;
    EthData *tmp = *data;
    struct cont_data context_data;
    context_data.ctx = ctx;

    context_data.ctx = ubus_connect(NULL);
    if (!context_data.ctx)
    {
        char file[256];
        snprintf(file, sizeof(file), "/sys/class/net/%s/statistics/%s", data->name, ftype);
        FILE *fl = fopen(file, "r");
        if (fl == NULL)
        {
            log_errorM("Could not open interface statistics");
            return;
        }
        char line[32];
        if (fgets(line, 20, fl) != NULL)
        {
            if (line == NULL)
            {
                log_errorM("Interface byte data empty");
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

    while(tmp){
        context_data.data = &tmp;
        char interface[128] = "network.interface.";
        strcat(interface,tmp->name);

        if (ubus_lookup_id(context_data.ctx, interface, &id) != UBUS_STATUS_OK)
        {
            ubus_free(context_data.ctx);
            log_errorM("Could not find \"network.interface\" in UBUS");
            return;
        }

        if (ubus_invoke(context_data.ctx, id, "status", NULL, parse_system_data, &context_data, 3000) != UBUS_STATUS_OK)
        {
            ubus_free(context_data.ctx);
            log_errorM("Could not call method \"status\" in UBUS for network interface");
            return;
        }
        next(&tmp);
    }
}
