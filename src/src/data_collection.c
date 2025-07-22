#include <assert.h>
#include <sys/sysinfo.h>
#include <sys/stat.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libubus.h>
#include <libubox/blobmsg_json.h>
#include <uci.h>

#include "../utils/logm.h"
#include "../utils/utils.h"
#include "data_collection.h"

enum{
    RESPONSE_MSG,
    __MAX_MSG
};

static const struct blobmsg_policy response_on_off_policy[__MAX_MSG] = {
    [RESPONSE_MSG] = {.name = "msg", .type = BLOBMSG_TYPE_STRING}
};

enum{
    ERROR_RESPONSE,
    __MAX_ERROR
};

static const struct blobmsg_policy error_policy[__MAX_ERROR] = {
    [ERROR_RESPONSE] = {.name = "Error", .type = BLOBMSG_TYPE_STRING}
};

static void parse_on_off_response_msg(struct ubus_request *req, int type, struct blob_attr *msg){
    struct blob_attr *tb[__MAX_MSG];
    tuya_data *dt = req->priv;
    if(!msg){
        log_infoM("No response");
        return;
    }
    blobmsg_parse(response_on_off_policy, __MAX_MSG, tb, blob_data(msg), blob_len(msg));

    if(!tb[RESPONSE_MSG]){
        log_infoM("No message data recieved");
        struct blob_attr *eb[__MAX_ERROR];
        blobmsg_parse(error_policy, __MAX_ERROR, eb, blob_data(msg),blob_len(msg));
        tuyalink_thing_property_report(dt->client,dt->deviceID, format_message_json("Error", blobmsg_get_string(eb[ERROR_RESPONSE])));
        return;
    }
    tuyalink_thing_property_report(dt->client,dt->deviceID, format_message_json("response", blobmsg_get_string(tb[RESPONSE_MSG])));
}

int toggle_led(struct ubus_context *ctx, tuya_data *dt)
{
    u_int32_t id;
    Json_data *data = dt->js_data;
    ctx = ubus_connect(NULL);
    if(!ctx)
    {
        log_errorM("Could not connect to UBUS");
        return -1;
    }

    if(ubus_lookup_id(ctx, "ESP", &id) != UBUS_STATUS_OK){
        ubus_free(ctx);
        log_errorM("Could not find \"ESP\" in UBUS");
        return -2;
    }
    struct blob_buf b = {};
    blob_buf_init(&b, 0);
    blobmsg_add_string(&b,"port",data->port);
    blobmsg_add_u32(&b,"pin",data->pin);
    if(ubus_invoke(ctx, id, data->state ? "on" : "off", b.head, parse_on_off_response_msg, dt, 3000) != UBUS_STATUS_OK){
        ubus_free(ctx);
        char message[256];
        sprintf(message,"Could not call method \"%s\" in UBUS", data->state ? "on" : "off");
        log_errorM(message);
        blob_buf_free(&b);
        return -3;
    }
    blob_buf_free(&b);
    ubus_free(ctx);
    return 0;
}

enum{
    PORTS,
    __MAX_PORTS
};

static const struct blobmsg_policy response_device_array_policy[__MAX_PORTS] = {
    [PORTS] = {.name = "ports", .type = BLOBMSG_TYPE_ARRAY}
};

enum{
    PORT_NAME,
    PORT_PID,
    PORT_VID,
    __MAX_PORTS_DATA
};

static const struct blobmsg_policy response_device_policy[__MAX_PORTS_DATA] = {
    [PORT_NAME] = {.name = "name", .type = BLOBMSG_TYPE_STRING},
    [PORT_VID] = {.name = "vendor", .type = BLOBMSG_TYPE_STRING},
    [PORT_PID] = {.name = "product", .type = BLOBMSG_TYPE_STRING}
};

static void parse_device_response_msg(struct ubus_request *req, int type, struct blob_attr *msg){
    struct blob_attr *ab[__MAX_PORTS];
    tuya_data *dt = req->priv;
    device_data *head = NULL;
    if(!msg){
        log_infoM("No response");
        return;
    }
    
    blobmsg_parse(response_device_array_policy, __MAX_PORTS, ab, blob_data(msg), blob_len(msg));
    if(!ab[PORTS]){
        log_infoM("No message data recieved");
        return;
    }
    struct blob_attr *cur;
    size_t rem;
    device_data *tmp = head;
    blobmsg_for_each_attr(cur, ab[PORTS], rem){
        struct blob_attr *tb[__MAX_PORTS_DATA];
        
        blobmsg_parse(response_device_policy, __MAX_PORTS_DATA, tb, blobmsg_data(cur), blobmsg_data_len(cur));
        if (!tb[PORT_NAME] || !tb[PORT_VID] || !tb[PORT_PID]) {
            log_infoM("Incomplete port data, skipping");
            continue;
        }
        device_data *data = malloc(sizeof(device_data));
        strncpy(data->port, blobmsg_get_string(tb[PORT_NAME]), sizeof(data->port)-1);
        strncpy(data->vid, blobmsg_get_string(tb[PORT_VID]), sizeof(data->vid)-1);
        strncpy(data->pid, blobmsg_get_string(tb[PORT_PID]), sizeof(data->pid)-1);
        data->next = NULL;
        if(head == NULL){
            head = data;
            tmp = head;
        }
        else {
            tmp->next = data;
            tmp = tmp->next;
        }
    }
    tuyalink_thing_property_report(dt->client,dt->deviceID, format_device_json("ports", head));
}

int get_devices(struct ubus_context *ctx, tuya_data *dt){
    u_int32_t id;
    ctx = ubus_connect(NULL);
    if(!ctx)
    {
        log_errorM("Could not connect to UBUS");
        return -1;
    }

    if(ubus_lookup_id(ctx, "ESP", &id) != UBUS_STATUS_OK){
        ubus_free(ctx);
        log_errorM("Could not find \"ESP\" in UBUS");
        return -2;
    }
    if(ubus_invoke(ctx, id, "get_devices", NULL, parse_device_response_msg,dt, 3000) != UBUS_STATUS_OK){
        ubus_free(ctx);
        char message[256];
        sprintf(message,"Could not call method \"get_devices\" in UBUS");
        log_errorM(message);
        return -3;
    }
    return 0;
}

enum{
    SENSOR_DATA,
    __MAX_DATA
};

static const struct blobmsg_policy sensor_policy[__MAX_DATA] = {
    [SENSOR_DATA] = {.name = "sensor_data", .type = BLOBMSG_TYPE_TABLE}
};

enum{
    SENSOR_TEMP,
    SENSOR_HUMID,
    __MAX_DATA_POINTS
};

static const struct blobmsg_policy sensor_data_policy[__MAX_DATA_POINTS] = {
    [SENSOR_TEMP] = {.name = "temperature", .type = BLOBMSG_TYPE_STRING},
    [SENSOR_HUMID] = {.name = "humidity", .type = BLOBMSG_TYPE_STRING}
};

static void parse_sensor_data_response_msg(struct ubus_request *req, int type, struct blob_attr *msg){
    struct blob_attr *ab[__MAX_DATA];
    tuya_data *dt = req->priv;
    if(!msg){
        log_infoM("No response");
        return;
    }
    blobmsg_parse( sensor_policy, __MAX_DATA, ab, blob_data(msg), blob_len(msg));
    if (!ab[SENSOR_DATA]) {
        log_infoM("Missing temperature or humidity data");
        struct blob_attr *eb[__MAX_ERROR];
        blobmsg_parse(error_policy, __MAX_ERROR, eb, blob_data(msg),blob_len(msg));
        tuyalink_thing_property_report(dt->client,dt->deviceID, format_message_json("Error", blobmsg_get_string(eb[ERROR_RESPONSE])));
        return;
    }
       
    struct blob_attr *tb[__MAX_DATA_POINTS];
    
    blobmsg_parse(sensor_data_policy, __MAX_DATA_POINTS, tb, blobmsg_data(ab[SENSOR_DATA]), blobmsg_data_len(ab[SENSOR_DATA]));
    if (!tb[SENSOR_TEMP] || !tb[SENSOR_HUMID]) {
        return;
    }
    
    
    tuyalink_thing_property_report(dt->client,dt->deviceID, format_sensor_json("sensorData", blobmsg_get_string(tb[SENSOR_TEMP]), blobmsg_get_string(tb[SENSOR_HUMID])));
}

int get_sensor_data(struct ubus_context *ctx, tuya_data *dt){
    u_int32_t id;
    ctx = ubus_connect(NULL);
    Json_data *data = dt->js_data;
    if(!ctx)
    {
        log_errorM("Could not connect to UBUS");
        return -1;
    }

    if(ubus_lookup_id(ctx, "ESP", &id) != UBUS_STATUS_OK){
        ubus_free(ctx);
        log_errorM("Could not find \"ESP\" in UBUS");
        return -2;
    }
    struct blob_buf b = {};
    blob_buf_init(&b, 0);
    blobmsg_add_string(&b, "port", data->port);
    blobmsg_add_u32(&b, "pin", data->pin);
    blobmsg_add_string(&b, "model", data->model);
    blobmsg_add_string(&b, "sensor", data->sensor);

    if(ubus_invoke(ctx, id, "get_sensor", b.head, parse_sensor_data_response_msg, dt, 3000) != UBUS_STATUS_OK){
        ubus_free(ctx);
        char message[256];
        sprintf(message,"Could not call method \"get_sensor\" in UBUS");
        log_errorM(message);
        blob_buf_free(&b);
        return -3;
    }
    blob_buf_free(&b);
    return 0;
}