#ifndef ARGS_H
#define ARGS_H

#include <stdbool.h>

/// @brief structure for saving arguments data
typedef struct arguments_t{
    char deviceId[128];
    char deviceSecret[128];
    char productId[128];
    bool daemonMode;
} arguments_t;

/// @brief function to parse the arguments
/// @param argc amount of arguments
/// @param argv recieved arguments
/// @param arguments argument data structure
void parse_arguments(int argc, char **argv, arguments_t *arguments);

#endif