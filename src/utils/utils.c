#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

#include <cjson/cJSON.h>

#include "logm.h"
#include "utils.h"

void free_device_list(device_data **data){
    device_data *toDelete = *data;
    while(toDelete != NULL){
        *data = (*data)->next;
        free(toDelete);
        toDelete = *data;
    }
}

/// @brief Method for creating a daemon process using double fork
/// @param flags Flags for the daemon
/// @return 0 if success -1 if failed
int become_daemon(int flags)
{
    int maxfd, fd;

    switch (fork())
    {
    case -1:
        return -1;
    case 0:
        break;
    default:
        _exit(EXIT_SUCCESS);
    }

    if (setsid() == -1)
        return -1;

    switch (fork())
    {
    case -1:
        return -1;
    case 0:
        break;
    default:
        _exit(EXIT_SUCCESS);
    }

    if (!(flags & BD_NO_UMASK0))
        umask(0);

    if (!(flags & BD_NO_CHDIR))
        chdir("/");

    if (!(flags & BD_NO_CLOSE_FILES))
    {
        maxfd = sysconf(_SC_OPEN_MAX);
        if (maxfd == -1)
            maxfd = BD_MAX_CLOSE;
        for (fd = 0; fd < maxfd; fd++)
            close(fd);
    }

    if (!(flags & BD_NO_REOPEN_STD_FDS))
    {
        close(STDIN_FILENO);

        fd = open("/dev/null", O_RDWR);
        if (fd != STDIN_FILENO)
            return -1;
        if (dup2(STDIN_FILENO, STDOUT_FILENO) != STDOUT_FILENO)
            return -2;
        if (dup2(STDIN_FILENO, STDERR_FILENO) != STDERR_FILENO)
            return -3;
    }

    return 0;
}
char *format_message_json(char *topic, char *msg){
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, topic, msg);
    char *string = cJSON_Print(root);
    cJSON_Delete(root);
    return string;
}

char *format_sensor_json(char *topic, char *temp, char *humid){
    cJSON *root = cJSON_CreateObject();
    cJSON *sensorData = cJSON_CreateObject();

    cJSON_AddStringToObject(sensorData, "temperature", temp);
    cJSON_AddStringToObject(sensorData, "humidity", humid);

    cJSON_AddItemToObject(root, topic, sensorData);

    char *string = cJSON_Print(root);

    log_debugM(string);
    log_debugM("cJSON formatted success");

    cJSON_Delete(root);
    return string;
}

char *format_device_json(char *topic, device_data *data){

    char *string = NULL;
    cJSON *root = cJSON_CreateObject();
    cJSON *devices = cJSON_CreateArray();

    device_data *tmp = data;

    while (tmp != NULL)
    {
        cJSON *item = cJSON_CreateObject();
        cJSON_AddStringToObject(item, "port", tmp->port);
        cJSON_AddStringToObject(item, "pid", tmp->pid);
        cJSON_AddStringToObject(item, "vid", tmp->vid);
        cJSON_AddItemToArray(devices, item);
        tmp = tmp->next;
    }
    cJSON_AddItemToObject(root, topic, devices);
    free(tmp);
    string = cJSON_Print(root);
    free_device_list(&data);
    cJSON_Delete(root);
    return string;
}

void parse_message_json(char *msg, Json_data *data){
    cJSON *root = cJSON_Parse(msg);
    if(!root){
        log_errorM("No message recieved");
        return;
    }
    cJSON *input_params = cJSON_GetObjectItem(root,"inputParams");
    if(input_params){
        cJSON *pin = cJSON_GetObjectItem(input_params,"pin");
        if(pin && cJSON_IsNumber(pin))
            data->pin = pin->valueint;
        cJSON *port = cJSON_GetObjectItem(input_params,"port");
        if(port && cJSON_IsString(port))
            strncpy(data->port, port->valuestring, sizeof(data->port)-1);
        cJSON *state = cJSON_GetObjectItem(input_params,"led_on_off");
        if(state && cJSON_IsBool(state))
            data->state = state->valueint;
        else
            data->state = NULL;
        cJSON *sensor = cJSON_GetObjectItem(input_params,"sensor");
        if(sensor && cJSON_IsString(sensor))
            strncpy(data->sensor, sensor->valuestring, sizeof(data->sensor)-1); 
        cJSON *model = cJSON_GetObjectItem(input_params, "model");
        if(sensor && cJSON_IsString)
            strncpy(data->model, model->valuestring, sizeof(data->model)-1);
    }
    cJSON *ac_code = cJSON_GetObjectItem(root,"actionCode");
    if(cJSON_IsString(ac_code))
        strncpy(data->ac_code, ac_code->valuestring, sizeof(data->ac_code)-1);
}