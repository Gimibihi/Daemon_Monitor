#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <time.h>
#include <libubus.h>

#include <tuya/mqtt_client_interface.h>
#include <tuya/tuyalink_core.h>
#include <tuya/tuya_error_code.h>

#include "eth_data.h"
#include "args.h"
#include "../utils/logm.h"
#include "tuya.h"
#include "data_collection.h"
#include "../utils/utils.h"


static bool run_program = true;

/// @brief Method to react and cleanup after recieving kill signal
/// @param sig signal which was recieved
void killSignal(int sig)
{
    run_program = false;
    log_infoM("kill signal recieved");
    close_loggingM();
}

int main(int argc, char **argv)
{

    tuya_mqtt_context_t client_instance;
    struct ubus_context *ctx;
    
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
            log_errorM("error starting daemon");
            close_loggingM();
            return EXIT_FAILURE;
        }

        start_loggingM(LOGNAME);
        log_infoM("starting");
    }
    else
        start_loggingM("MONITOR");

    tuya_mqtt_context_t *client = &client_instance;
    if(tuya_setup(&client, args, &ret) != 0){ 
        run_program = false;
        log_errorM("Failed to connect to server\n Shutting down");
    }
    while (run_program)
    {
        char *string = NULL;
        Storage data;
        /* Loop to receive packets, and handles client keepalive */
        tuya_mqtt_loop(client);
        collect_data(&data, ctx);
        string = format_data_json(data);
        delete_list(&data.Interfaces);

        tuyalink_thing_property_report(client, args.deviceId, string);
        free(string);
         struct timespec ts;
        ts.tv_sec = 0;
        ts.tv_nsec = 1000 * 1000000L;  // 100 ms = 100,000,000 ns
        nanosleep(&ts, NULL);
    }

    tuya_mqtt_disconnect(&client_instance);
    tuya_mqtt_deinit(&client_instance);

    return ret;
}
