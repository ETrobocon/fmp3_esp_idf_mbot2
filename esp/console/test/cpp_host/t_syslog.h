#ifndef CPP_HOST_T_SYSLOG_H
#define CPP_HOST_T_SYSLOG_H

#define LOG_EMERG		0
#define LOG_ERROR		3
#define LOG_NOTICE		5

static inline void
syslog(int level, const char *format, ...)
{
	(void) level;
	(void) format;
}

#endif /* CPP_HOST_T_SYSLOG_H */
