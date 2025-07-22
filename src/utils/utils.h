
#include <stdint.h>
#include <tuya/mqtt_client_interface.h>
#include <tuya/tuyalink_core.h>
#ifndef UTILS_H
#define UTILS_H

#define BD_NO_CHDIR 01          /* Don't chdir ("/") */
#define BD_NO_CLOSE_FILES 02    /* Don't close all open files */
#define BD_NO_REOPEN_STD_FDS 04 /* Don't reopen stdin, stdout, and stderr \
                                   to /dev/null */
#define BD_NO_UMASK0 010        /* Don't do a umask(0) */
#define BD_MAX_CLOSE 8192       /* Max file descriptors to close if \
                                   sysconf(_SC_OPEN_MAX) is indeterminate */




typedef struct Json_data{
    int pin;
    char port[128];
    char ac_code[256];
    char sensor[256];
    char model[256];
    bool state;
} Json_data;

typedef struct device_data{
    char port[128];
    char pid[128];
    char vid[128];
    struct device_data *next;
} device_data;

typedef struct tuya_data{
    tuya_mqtt_context_t *client;
    char *deviceID;
    struct Json_data *js_data;
} tuya_data;

void free_device_list(device_data **data);

void parse_message_json(char *msg, Json_data *data);

char *format_message_json(char *topic, char *msg);

char *format_device_json(char *topic, device_data *data);

char *format_sensor_json(char *topic, char *temp, char *humid);

/// @brief Method for creating a daemon process using double fork
/// @param flags Flags for the daemon
/// @return 0 if success -1 if failed
int become_daemon(int flags);

#endif