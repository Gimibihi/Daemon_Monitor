#ifndef LOGM_H
#define LOGM_H

void start_loggingM(const char *NAME);

void log_errorM(char *msg);

void close_loggingM();

void log_infoM(char *msg);

void log_debugM(char *msg);

#endif