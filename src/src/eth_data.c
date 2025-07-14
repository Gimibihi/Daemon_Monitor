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

    struct ifaddrs *addr;
    struct ifaddrs *tmpaddr;
    if (getifaddrs(&addr) == -1)
    {
        log_errorM("Failed to retrieve interface data");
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
                log_errorM("Malloc failed");
                log_debugM("Malloc failed in interfaces");
                return;
            }

            strncpy(tmp->name, tmpaddr->ifa_name, sizeof(tmp->name)-1);
            struct sockaddr_in *saddr = (struct sockaddr_in *)tmpaddr->ifa_addr;
            inet_ntop(AF_INET, &saddr->sin_addr, tmp->ipAddress, sizeof(tmp->ipAddress)-1);

            struct sockaddr_in *smask = (struct sockaddr_in *)tmpaddr->ifa_netmask;
            inet_ntop(AF_INET, &smask->sin_addr, tmp->mask, sizeof(tmp->mask)-1);
            
            get_transfer_data(tmp, "rx_bytes");
            get_transfer_data(tmp, "tx_bytes");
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
static void get_transfer_data(EthData *data, char *ftype)
{

    if (data != NULL)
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
    return;
}