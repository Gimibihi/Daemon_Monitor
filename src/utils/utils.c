#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

#include <cjson/cJSON.h>

#include "logm.h"
#include "../src/eth_data.h"
#include "utils.h"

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

/// @brief method for creating json string to send to cloud
/// @param data struct which is to be turned to a json
/// @return formated json
char *format_data_json(Storage data)
{
    char *string = NULL;
    cJSON *root = cJSON_CreateObject();
    cJSON *interfaces = cJSON_CreateArray();
    cJSON_AddNumberToObject(root, "total_ram", data.TotalRam);
    cJSON_AddNumberToObject(root, "free_ram", data.FreeRam);
    cJSON_AddNumberToObject(root, "uptime", data.Uptime);
    cJSON_AddNumberToObject(root, "cpu_util", data.CPUtil);

    EthData *inter = data.Interfaces;

    while (inter != NULL)
    {
        cJSON *item = cJSON_CreateObject();
        cJSON_AddStringToObject(item, "name", inter->name);
        cJSON_AddStringToObject(item, "address", inter->ipAddress);
        cJSON_AddStringToObject(item, "mask", inter->mask);
        cJSON_AddNumberToObject(item, "download_bytes", inter->downloadBytes);
        cJSON_AddNumberToObject(item, "upload_bytes", inter->uploadBytes);
        cJSON_AddItemToArray(interfaces, item);
        next(&inter);
    }
    cJSON_AddItemToObject(root, "interfaces", interfaces);
    free(inter);
    string = cJSON_Print(root);
    cJSON_Delete(root);
    return string;
}

/// @brief Method for logging recieved messages to file
/// @param msg data of the recieved message
void write_to_file(char *msg)
{
    FILE *fl = NULL;

    fl = fopen("/tmp/tuya_action.log", "a");
    if (!fl)
    {
        log_errorM("Failed to open tuya log file");
        return;
    }
    strcat(msg, "\n");
    if (fputs(msg, fl) == EOF)
    {
        log_errorM("Failed to write to tuya log file");
        fclose(fl);
        return;
    }

    if (fflush(fl) != 0)
    {
        log_errorM("Failed fflush");
        fclose(fl);
        return;
    }

    fclose(fl);
}