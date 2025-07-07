#include <stdio.h>
#include <stdlib.h>

#include "eth_data.h"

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