#include "args.h"

void on_messages(tuya_mqtt_context_t *context, void *user_data, const tuyalink_message_t *msg);

int tuya_setup(tuya_mqtt_context_t **client, arguments_t args, int *ret);