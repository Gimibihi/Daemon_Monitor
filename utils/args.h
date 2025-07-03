#ifndef ARGS_H
#define ARGS_H

#include <stdbool.h>

// Define a struct to hold parsed arguments
typedef struct arguments_t{
    char deviceId[128];
    char deviceSecret[128];
    char productId[128];
    bool daemonMode;
} arguments_t;

// Function to parse arguments
void parse_arguments(int argc, char **argv, arguments_t *arguments);

#endif