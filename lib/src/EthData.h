#ifndef ETHDATA_H
#define ETHDATA_H
typedef struct EthData
{
    char name[30];
    char ipAddress[30];
    char mask[30];
    long long int downloadBytes;
    long long int uploadBytes;
    struct EthData *next;
} EthData;

void delete_list(EthData **data);

void next(EthData **data);

void add(EthData **list, EthData *item);
#endif