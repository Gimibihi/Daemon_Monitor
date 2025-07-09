#ifndef LOGM_H
#define LOGM_H

/// @brief method for starting logging with syslog
/// @param NAME name of the loggable item to be shown
void start_loggingM(const char *NAME);

/// @brief log an error
/// @param msg data of the log message
void log_errorM(char *msg);

/// @brief stop logging
void close_loggingM();

/// @brief log standart information
/// @param msg data of the log message
void log_infoM(char *msg);

/// @brief log debug information
/// @param msg data of the log message
void log_debugM(char *msg);

#endif