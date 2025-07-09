#ifndef DATACOLLECTION_H
#define DATACOLLECTION_H

#include "eth_data.h"
#include "../utils/utils.h"

void collect_data(Storage *data);

long double get_uptime();

void get_cpu_times(long long int *idle, long long int *total);

double get_cpu_util();

#endif