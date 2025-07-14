#ifndef ETHDATA_H
#define ETHDATA_H


/// @brief Data structure for saving info about ethernet interfaces
typedef struct EthData
{
    char name[30];
    char ipAddress[30];
    char mask[30];
    long long int downloadBytes;
    long long int uploadBytes;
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

void get_interfaces(EthData **data);

static void get_transfer_data(EthData *data, char *ftype);
#endif