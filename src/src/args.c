#include <argp.h>
#include <string.h>

#include "args.h"

/// @brief internal structure for configing the availabe options
static struct argp_option options[] = {
    {"deviceId", 'd', "DEVICE_ID", 0, "Tuya Device ID",0},
    {"deviceSecret", 's', "DEVICE_SECRET", 0, "Tuya Device Secret",0},
    {"productId", 'p', "PRODUCT_ID", 0, "Tuya Product Secret",0},
    {"daemon", 'D', "DAEMON", OPTION_ARG_OPTIONAL, "Runs as a daemon",0},
    {0}};

/// @brief method for parsing the recieved arguments
/// @param key argument identifier
/// @param arg recieved arguments
/// @param state used to pass the data structure for saving argument data
/// @return execution succcess value of 0 or erro value -1
static error_t parse_opt(int key, char *arg, struct argp_state *state)
{
    arguments_t *args = state->input;

    switch (key)
    {
    case 'd':
        strncpy(args->deviceId, arg, sizeof(args->deviceId) - 1);
        break;
    case 's':
        strncpy(args->deviceSecret, arg, sizeof(args->deviceSecret) - 1);
        break;
    case 'p':
        strncpy(args->productId, arg, sizeof(args->productId) - 1);
        break;
    case 'D':
        args->daemonMode = true;
        break;
    case ARGP_KEY_ARG:
        if (state->arg_num > 4)
        {
            argp_usage(state);
            return -1;
        }
    case ARGP_KEY_END:
        if (state->arg_num < 3)
        {
            if (args->deviceId[0] == '\0' || args->deviceSecret[0] == '\0' || args->productId[0] == '\0')
            {
                argp_usage(state);
                return -1;
            }
        }

    default:
        return ARGP_ERR_UNKNOWN;
    }
    return 0;
}

/// @brief 
static struct argp argp = {
    options,
    parse_opt,
    NULL,
    "Program to connect to tuya for monitoring"};

/// @brief method to initiate parsing
/// @param argc amount of arguments
/// @param argv arguments
/// @param arguments structure to save arguments
void parse_arguments(int argc, char **argv, arguments_t *arguments)
{
    memset(arguments, 0, sizeof(arguments_t));
    argp_parse(&argp, argc, argv, 0, 0, arguments);
}