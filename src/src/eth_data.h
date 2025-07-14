#ifndef ETHDATA_H
#define ETHDATA_H

#include <libubus.h>

/// @brief Data structure for saving info about ethernet interfaces
typedef struct EthData
{
    char name[30];
    char ipAddress[30];
    char mask[30];
    uint32_t downloadBytes;
    uint32_t uploadBytes;
    struct EthData *next;
} EthData;

/// @brief method for deleting the whole list once it is not needed
/// @param data the list of data
void delete_list(EthData **data);

/// @brief method for travercing the linked list
/// @param data the list of data
void next(EthData **data);

/// @brief method for adding a new element to the list
/// @param list the list of data
/// @param item the item which is to be added
void add(EthData **list, EthData *item);

void get_interfaces(EthData **data, struct ubus_context *ctx);

static void get_transfer_data(EthData *data, struct ubus_context *ctx, char *dev);
#endif