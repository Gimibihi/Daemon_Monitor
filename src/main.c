#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/sysinfo.h>
#include <string.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <argp.h>
#include <unistd.h>
#include <logm.h>
#include <cJSON.h>
#include <signal.h>
#include <math.h>

#include "tuya_cacert.h"
#include "tuya_error_code.h"
#include "system_interface.h"
#include "mqtt_client_interface.h"
#include "tuyalink_core.h"

#include "EthData.h"
#include "Utils.h"
#include "args.h"

tuya_mqtt_context_t client_instance;

/// @brief Local storage of all the data about device
typedef struct Storage
{
    long int TotalRam;
    long int FreeRam;
    long double Uptime;
    double CPUtil;
    EthData *Interfaces;
} Storage;

static EthData *ethData = NULL;
static char *string = NULL;
Storage *data = NULL;

/// @brief Method to react and cleanup after recieving kill signal
/// @param sig signal which was recieved
void killSignal(int sig)
{
    log_infoM("kill signal recieved");
    close_loggingM();
    delete_list(&ethData);
    free(data);
    tuya_mqtt_disconnect(&client_instance);
    exit(sig);
}

/// @brief method for reacting to recieved message
/// @param context the mqtt broker 
/// @param user_data the users data
/// @param msg the revieved message
void on_messages(tuya_mqtt_context_t *context, void *user_data, const tuyalink_message_t *msg)
{
    switch (msg->type)
    {
    case THING_TYPE_ACTION_EXECUTE:
        write_to_file(msg->data_string);
        break;
    default:
        break;
    }
}

/// @brief method for creating json string to send to cloud
/// @param data struct which is to be turned to a json
/// @return formated json
char *format_data_json(Storage *data)
{
    char *string = NULL;
    cJSON *root = cJSON_CreateObject();
    cJSON *interfaces = cJSON_CreateArray();
    cJSON_AddNumberToObject(root, "TotalRam", data->TotalRam);
    cJSON_AddNumberToObject(root, "FreeRam", data->FreeRam);
    cJSON_AddNumberToObject(root, "Uptime", data->Uptime);
    cJSON_AddNumberToObject(root, "CPUtil", data->CPUtil);

    EthData *inter = data->Interfaces;

    while (inter != NULL)
    {
        cJSON *item = cJSON_CreateObject();
        cJSON_AddStringToObject(item, "Name", inter->name);
        printf("Name: %s\n", inter->name);
        cJSON_AddStringToObject(item, "Address", inter->ipAddress);
        cJSON_AddStringToObject(item, "Mask", inter->mask);
        cJSON_AddNumberToObject(item, "DownloadBytes", inter->downloadBytes);
        cJSON_AddNumberToObject(item, "UploadBytes", inter->uploadBytes);
        cJSON_AddItemToArray(interfaces, item);
        next(&inter);
    }
    cJSON_AddItemToObject(root, "Interfaces", interfaces);
    free(inter);
    string = cJSON_Print(root);
    cJSON_Delete(root);
    return string;
}

int main(int argc, char **argv)
{
    signal(SIGTERM, killSignal);
    signal(SIGINT, killSignal);
    arguments_t args;
    parse_arguments(argc, argv, &args);

    int ret = OPRT_OK;
    int daemon = 0;
    const char *LOGNAME = "DAEMON_MONITOR";
    if (args.daemonMode)
    {
        daemon = become_daemon(0);
        if (daemon)
        {
            log_errorM("error starting");
            close_loggingM();
            return EXIT_FAILURE;
        }

        start_loggingM(LOGNAME);
        log_infoM("starting");
    }

    struct sysinfo sinfo;

    tuya_mqtt_context_t *client = &client_instance;

    ret = tuya_mqtt_init(client, &(const tuya_mqtt_config_t){
                                     .host = "m1.tuyacn.com",
                                     .port = 8883,
                                     .cacert = tuya_cacert_pem,
                                     .cacert_len = sizeof(tuya_cacert_pem),
                                     .device_id = args.deviceId,
                                     .device_secret = args.deviceSecret,
                                     .keepalive = 1000,
                                     .timeout_ms = 2000,
                                     .on_messages = on_messages});
    assert(ret == OPRT_OK);

    ret = tuya_mqtt_connect(client);
    assert(ret == OPRT_OK);
    data = malloc(sizeof(Storage));
    for (;;)
    {
        /* Loop to receive packets, and handles client keepalive */
        tuya_mqtt_loop(client);
        sysinfo(&sinfo);
        data->TotalRam = sinfo.totalram;
        data->FreeRam = sinfo.freeram;
        data->Uptime = get_uptime();
        data->CPUtil = round(get_cpu_util() * 10.0) / 10.0;
        get_interfaces(&ethData);
        EthData *tmp = ethData;
        while (tmp != NULL)
        {
            get_transfer_data(tmp, "rx_bytes");
            get_transfer_data(tmp, "tx_bytes");
            next(&tmp);
        }
        data->Interfaces = ethData;
        string = format_data_json(data);

        tuyalink_thing_property_report(client, NULL, string);
        free(string);
        delete_list(&ethData);
        system_sleep(500);
    }
    free(data);

    return ret;
}
