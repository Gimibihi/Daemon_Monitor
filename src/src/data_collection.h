#ifndef DATACOLLECTION_H
#define DATACOLLECTION_H

#include "eth_data.h"
#include "../utils/utils.h"

void collect_data(Storage *data, struct ubus_context *ctx);

#endif