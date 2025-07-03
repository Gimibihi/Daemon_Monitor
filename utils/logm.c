#include <sys/syslog.h>

void start_loggingM(const char *NAME)
{
    openlog(NAME, LOG_PID, LOG_DAEMON);
    syslog(LOG_DAEMON | LOG_INFO, "starting");
}

void log_errorM(char *msg)
{
    syslog(LOG_DAEMON | LOG_ERR, msg);
}

void close_loggingM()
{
    closelog;
}

void log_infoM(char *msg)
{
    syslog(LOG_DAEMON | LOG_INFO, msg);
}

void log_debugM(char *msg)
{
    syslog(LOG_DAEMON | LOG_DEBUG, msg);
}