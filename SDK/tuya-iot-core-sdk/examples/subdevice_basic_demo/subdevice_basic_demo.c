#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/sysinfo.h>

#include "cJSON.h"
#include "tuya_cacert.h"
#include "tuya_log.h"
#include "tuya_error_code.h"
#include "system_interface.h"
#include "mqtt_client_interface.h"
#include "tuyalink_core.h"

const char productId[] = "3yeznwangwbvieyd";
const char deviceId[] = "2615dec0dd2e6660e3sjob";
const char deviceSecret[] = "21JKmyZ09sxnT6MA";

tuya_mqtt_context_t client_instance;


void on_connected(tuya_mqtt_context_t* context, void* user_data)
{
    TY_LOGI("on connected");
    tuyalink_subdevice_bind(context, "[{\"productId\":\"SystemMonitor\",\"nodeId\":\"696969\",\"clientId\":\"Klient1\"}]");
    tuyalink_subdevice_topo_get(context);
}

void on_disconnect(tuya_mqtt_context_t* context, void* user_data)
{
    TY_LOGI("on disconnect");
}

void on_messages(tuya_mqtt_context_t* context, void* user_data, const tuyalink_message_t* msg)
{
    TY_LOGI("on message id:%s, type:%d, code:%d", msg->msgid, msg->type, msg->code);
    switch (msg->type) {
        case THING_TYPE_DEVICE_SUB_BIND_RSP:
            TY_LOGI("bind response:%s\r\n", msg->data_string);
            break;

        case THING_TYPE_DEVICE_TOPO_GET_RSP:
            TY_LOGI("get topo response:%s\r\n", msg->data_string);
            break;
        default:
            break;
    }
    printf("\r\n");
}

int main(int argc, char** argv)
{
    int ret = OPRT_OK;
    int ran;
    char payloyd[256];

    struct sysinfo sinfo;
    

    tuya_mqtt_context_t* client = &client_instance;

    ret = tuya_mqtt_init(client, &(const tuya_mqtt_config_t) {
        .host = "m1.tuyacn.com",
        .port = 8883,
        .cacert = tuya_cacert_pem,
        .cacert_len = sizeof(tuya_cacert_pem),
        .device_id = deviceId,
        .device_secret = deviceSecret,
        .keepalive = 100,
        .timeout_ms = 2000,
        .on_connected = on_connected,
        .on_disconnect = on_disconnect,
        .on_messages = on_messages
    });
    assert(ret == OPRT_OK);

    ret = tuya_mqtt_connect(client);
    assert(ret == OPRT_OK);
    sysinfo(&sinfo);
    snprintf(payloyd,sizeof(payloyd),"{\"Total Ram\":{\"value\":%ld,\"time\":1631708204231}}",sinfo.totalram);
    tuyalink_thing_property_report(client, NULL, payloyd);

    for (;;) {
        sysinfo(&sinfo);
        /* Loop to receive packets, and handles client keepalive */
        tuya_mqtt_loop(client);
        snprintf(payloyd,sizeof(payloyd),"{\"Free Ram\":{\"value\":%ld,\"time\":1631708204231}}",sinfo.freeram);
        tuyalink_thing_property_report(client, NULL, payloyd);
    }

    return ret;
}
