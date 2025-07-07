#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

#include "tuya_cacert.h"
#include "tuya_error_code.h"
#include "system_interface.h"
#include "mqtt_client_interface.h"
#include "tuyalink_core.h"

#include "eth_data.h"
#include "utils.h"
#include "args.h"
#include "logm.h"


static bool run_program = true;

/// @brief Method to react and cleanup after recieving kill signal
/// @param sig signal which was recieved
void killSignal(int sig)
{
    run_program = false;
    log_infoM("kill signal recieved");
    close_loggingM();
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

void tuya_setup(tuya_mqtt_context_t **client, arguments_t args, int *ret){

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
        return;
    }
    *ret = tuya_mqtt_connect(*client);
    if(*ret != OPRT_OK){
        return;
    }
}

int main(int argc, char **argv)
{

    tuya_mqtt_context_t client_instance;
    
    int ret = OPRT_OK;
    signal(SIGTERM, killSignal);
    signal(SIGINT, killSignal);
    signal(SIGQUIT, killSignal);
    signal(SIGHUP, killSignal);
    arguments_t args;
    parse_arguments(argc, argv, &args);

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

    tuya_mqtt_context_t *client = &client_instance;
    tuya_setup(&client, args, &ret);
    while (run_program)
    {
        char *string = NULL;
        Storage data;
        /* Loop to receive packets, and handles client keepalive */
        tuya_mqtt_loop(client);
        collect_data(&data);
        string = format_data_json(data);
        delete_list(&data.Interfaces);

        tuyalink_thing_property_report(client, args.deviceId, string);
        free(string);
        system_sleep(100);
    }

    tuya_mqtt_disconnect(&client_instance);
    tuya_mqtt_deinit(&client_instance);

    return ret;
}
