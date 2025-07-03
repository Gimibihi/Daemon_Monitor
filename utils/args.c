#include <argp.h>
#include <string.h>

#include "args.h"

static struct argp_option options[] = {
    {"deviceId", 'd', "DEVICE_ID", 0, "Tuya Device ID"},
    {"deviceSecret", 's', "DEVICE_SECRET", 0, "Tuya Device Secret"},
    {"productId", 'p', "PRODUCT_ID", 0, "Tuya Product Secret"},
    {"daemon", 'D', "DAEMON", OPTION_ARG_OPTIONAL, "Runs as a daemon"},
    {0}};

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
        strncpy(args->productId, args, sizeof(args->productId) - 1);
        break;
    case 'D':
        args->daemonMode = true;
        break;
    case ARGP_KEY_ARG:
        if (state->arg_num > 4)
        {
            argp_usage(state);
            return 0;
        }
    case ARGP_KEY_END:
        if (state->arg_num < 3)
        {
            if (args->deviceId[0] == '\0' || args->deviceSecret[0] == '\0' || args->productId == '\0')
            {
                argp_usage(state);
                return 0;
            }
        }

    default:
        return ARGP_ERR_UNKNOWN;
    }
    return 0;
}

static struct argp argp = {
    options,
    parse_opt,
    NULL,
    "Program to connect to tuya for monitoring"};

void parse_arguments(int argc, char **argv, arguments_t *arguments)
{
    memset(arguments, 0, sizeof(arguments_t));
    argp_parse(&argp, argc, argv, 0, 0, arguments);
}