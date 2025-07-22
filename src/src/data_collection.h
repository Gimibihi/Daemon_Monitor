#ifndef DATACOLLECTION_H
#define DATACOLLECTION_H

#include "../utils/utils.h"

int toggle_led(struct ubus_context *ctx, tuya_data *dt);

int get_devices(struct ubus_context *ctx, tuya_data *dt);

int get_sensor_data(struct ubus_context *ctx, tuya_data *dt);

#endif