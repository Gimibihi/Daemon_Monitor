#include <tuya/tuya_error_code.h>
#include <tuya/system_interface.h>
#include <tuya/mqtt_client_interface.h>
#include <tuya/tuyalink_core.h>
#include <cjson/cJSON.h>

#include "args.h"
#include "tuya_cacrt.h"
#include "data_collection.h"
#include "../utils/utils.h"
#include "../utils/logm.h"

/// @brief method for reacting to recieved message
/// @param context the mqtt broker 
/// @param user_data the users data
/// @param msg the revieved message
void on_messages(tuya_mqtt_context_t *context, void *user_data, const tuyalink_message_t *msg)
{
    struct ubus_context *ctx;
    tuya_data *dt = malloc(sizeof(tuya_data));
    dt->client = context;
    dt->deviceID = msg->device_id;
    Json_data *data = malloc(sizeof(Json_data));
    switch (msg->type)
    {
    case THING_TYPE_ACTION_EXECUTE:
        parse_message_json(msg->data_string, data);
        dt->js_data = data;
        if(strcmp(data->ac_code,"on_off_led")==0){
            toggle_led(ctx,dt);
        }
        else if(strcmp(data->ac_code,"get_devices")==0){
            get_devices(ctx,dt);
        }
        else if(strcmp(data->ac_code, "get_sensor_data")==0){
            get_sensor_data(ctx,dt);
        }
        free(data);
        free(dt);
        break;
    default:
        free(dt);       
        free(data);
        break;
    }
}

int tuya_setup(tuya_mqtt_context_t **client, arguments_t args, int *ret){

    *ret = tuya_mqtt_init(*client, &(const tuya_mqtt_config_t){
                                     .host = "m1.tuyacn.com",
                                     .port = 8883,
                                     .cacert = tuya_cacert_pem,
                                     .cacert_len = sizeof(tuya_cacert_pem),
                                     .device_id = args.deviceId,
                                     .device_secret = args.deviceSecret,
                                     .keepalive = 1000,
                                     .timeout_ms = 2000,
                                     .on_messages = on_messages});
    if(*ret != OPRT_OK){
        return -1;
    }
    *ret = tuya_mqtt_connect(*client);
    if(*ret != OPRT_OK){
        return-1;
    }
    return 0;
}
