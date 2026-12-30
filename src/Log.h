#ifndef LOG_H
#define LOG_H

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

typedef struct log_event LogEvent;

/* 日志级别 */
enum {
    LOG_TRACE,
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR,
    LOG_FATAL,
};

typedef void (*LogFn)(LogEvent* ev);
typedef void (*LockFn)(bool lock, void* udata);

/* 定义一些工具宏函数 */
#define log_trace(...) log_log(LOG_TRACE, __FILE__, __LINE__, __VA_ARGS__)
#define log_debug(...) log_log(LOG_DEBUG, __FILE__, __LINE__, __VA_ARGS__)
#define log_info(...) log_log(LOG_INFO, __FILE__, __LINE__, __VA_ARGS__)
#define log_warn(...) log_log(LOG_WARN, __FILE__, __LINE__, __VA_ARGS__)
#define log_error(...) log_log(LOG_ERROR, __FILE__, __LINE__, __VA_ARGS__)
#define log_fatal(...) log_log(LOG_FATAL, __FILE__, __LINE__, __VA_ARGS__)

void log_setlock(LockFn fn, void* udata);
void log_setlevel(int level);
void log_setquiet(bool quiet);

/* 添加日志接收端  */
int log_addsink(LogFn fn, void* sink, int level);
int log_addfile(FILE* fp, int level);

/* 记录日志 */
void log_log(int level, const char* file, int line, const char* fmt, ...);

#endif
