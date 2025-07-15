#include <stdio.h>
#include <stdlib.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <libubus.h>
#include <libubox/blobmsg_json.h>

#include "eth_data.h"
#include "../utils/logm.h"

struct cont_data
{
    struct ubus_context *ctx;
    EthData **data;
};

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

enum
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
    [TX_BYTES] = {.name = "tx_bytes", .type = BLOBMSG_TYPE_INT32},
    [RX_BYTES] = {.name = "rx_bytes", .type = BLOBMSG_TYPE_INT32}};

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
    if (mb[RX_BYTES])
        data->downloadBytes = blobmsg_get_u32(mb[RX_BYTES]);
    if (mb[TX_BYTES])
        data->uploadBytes = blobmsg_get_u32(mb[TX_BYTES]);
}
/// @brief Fourth method
/// @param data 
/// @param ctx 
/// @param dev 
static void get_transfer_data(EthData *data, struct ubus_context *ctx, char *dev)
{
    u_int32_t id;
    struct blob_buf b;

    if (ubus_lookup_id(ctx, "network.device", &id) != UBUS_STATUS_OK)
    {
        log_errorM("Could not find \"network.device\" in UBUS");
        return;
    }

    blob_buf_init(&b, 0);
    blobmsg_add_string(&b, "name", dev);
    if (ubus_invoke(ctx, id, "status", &b, parse_transfer_data, data, 3000) != UBUS_STATUS_OK)
    {
        log_errorM("Could not call method \"status\" in UBUS");
        return;
    }
}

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
    blob_for_each_attr(cur, db, rem)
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

enum
{
    DEVICE_INFO,
    IPV4_ADDR,
    __IFACE_ATTR_MAX
};

static const struct blobmsg_policy interface_attr_policy[__IFACE_ATTR_MAX] = {
    [DEVICE_INFO] = {.name = "device", .type = BLOBMSG_TYPE_STRING},
    [IPV4_ADDR] = {.name = "ipv4-address", .type = BLOBMSG_TYPE_ARRAY}};

/// @brief Second Method to get called
/// @param req 
/// @param type 
/// @param msg 
static void parse_system_data(struct ubus_request *req, int type, struct blob_attr *msg)
{
    struct blob_attr *tb[__IFACE_MAX];
    struct cont_data *context_data = (struct cont_data *)req->priv;
    EthData *head = NULL;
    struct ubus_context *ctx = context_data->ctx;

    if (!msg)
    {
        log_errorM("No UBUS interface data received");
        return;
    }
    //log_debugM(blobmsg_format_json_indent(msg, true, 0));
    if(blobmsg_parse(interface_policy, __IFACE_MAX, tb, blobmsg_data(msg), blobmsg_len(msg)) == 0){
        log_errorM("blobmsg_parse failed for interface_policy");
        return;
    }
    if (!tb[IFACE_INFO])
    {
        log_errorM("No Interface Data");
        return;
    }

    struct blob_attr *cur;
    int rem;

    blob_for_each_attr(cur, tb[IFACE_INFO], rem)
    {
        log_debugM("Entered foreach");
        EthData *tmp = calloc(1, sizeof(EthData));
        struct blob_attr *itb[__IFACE_ATTR_MAX];
        blobmsg_parse(interface_attr_policy, __IFACE_ATTR_MAX, itb, blobmsg_data(cur), blobmsg_data_len(cur));
        if (!itb[DEVICE_INFO]){
            log_infoM("No devices");
            free(tmp);
            continue;
        }
        if (!itb[IPV4_ADDR]){
            log_infoM("Device does not have ip");
            free(tmp);
            continue;
        }
        char *dev = blobmsg_get_string(itb[DEVICE_INFO]);
        log_debugM(dev);
        if (!strcmp(dev, "lo")){
            free(tmp);
            continue;
        }
        strncpy(tmp->name, dev, sizeof(tmp->name));
        parse_address_data(itb[IPV4_ADDR], tmp);
        get_transfer_data(tmp, ctx, dev);
        add(&head, tmp);
    }
    *(context_data->data) = head;
}
/// @brief First method to get called
/// @param data Data block
/// @param ctx context pointer for ubus
void get_interfaces(EthData **data, struct ubus_context *ctx)
{

    u_int32_t id;

    struct cont_data context_data;
    context_data.ctx = ctx;
    context_data.data = data;

    context_data.ctx = ubus_connect(NULL);
    if (!context_data.ctx)
    {
        log_errorM("Could not connect to UBUS");
        return;
    }

    if (ubus_lookup_id(context_data.ctx, "network.interface", &id) != UBUS_STATUS_OK)
    {
        ubus_free(context_data.ctx);
        log_errorM("Could not find \"network.interface\" in UBUS");
        return;
    }

    if (ubus_invoke(context_data.ctx, id, "dump", NULL, parse_system_data, &context_data, 3000) != UBUS_STATUS_OK)
    {
        ubus_free(context_data.ctx);
        log_errorM("Could not call method \"dump\" in UBUS");
        return;
    }
}
