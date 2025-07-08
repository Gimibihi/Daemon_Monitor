#include <sys/syslog.h>

/// @brief method for starting logging with syslog
/// @param NAME name of the loggable item to be shown
void start_loggingM(const char *NAME)
{
    openlog(NAME, LOG_PID, LOG_DAEMON);
    syslog(LOG_DAEMON | LOG_INFO, "starting");
}

/// @brief log an error
/// @param msg data of the log message
void log_errorM(char *msg)
{
    syslog(LOG_DAEMON | LOG_ERR, msg);
}

/// @brief stop logging
void close_loggingM()
{
    closelog;
}

/// @brief log standart information
/// @param msg data of the log message
void log_infoM(char *msg)
{
    syslog(LOG_DAEMON | LOG_INFO, msg);
}

/// @brief log debug information
/// @param msg data of the log message
void log_debugM(char *msg)
{
    syslog(LOG_DAEMON | LOG_DEBUG, msg);
}