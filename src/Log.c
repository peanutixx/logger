#include "Log.h"

#define MAX_SINKS 32

static const char* LEVEL_STRINGS[] = {
    "TRACE",
    "DEBUG",
    "INFO",
    "WARN",
    "ERROR",
    "FATAL",
};

/* ANSI转义序列，用于终端设置颜色 */
static const char* LEVEL_COLORS[] = {
    "\x1b[94m", // 亮蓝色
    "\x1b[36m", // 青色
    "\x1b[32m", // 绿色
    "\x1b[33m", // 黄色
    "\x1b[31m", // 红色
    "\x1b[35m", // 品红
};

struct log_event {
    va_list ap;
    struct tm time;
    void* sink;
    const char* fmt;
    const char* file;
    int line;
    int level;
};

typedef struct {
    LogFn fn;
    void* sink;
    int level;
} LogSink;

/* 单例 */
static struct {
    LockFn lockfn;
    void* udata;
    int level; // 低于level的日志不会输出到终端
    bool quiet; // 静默模式 (日志是否输出到终端)
    LogSink sinks[MAX_SINKS];
} Log = { .level = LOG_INFO }; // 默认日志级别为INFO

static void init_event(LogEvent* ev, void* sink)
{
    time_t now = time(NULL);
    localtime_r(&now, &(ev->time));
    ev->sink = sink;
}

static void lock(void)
{
    if (Log.lockfn) {
        Log.lockfn(true, Log.udata);
    }
}

static void unlock(void)
{
    if (Log.lockfn) {
        Log.lockfn(false, Log.udata);
    }
}

static void log_terminal(LogEvent* ev)
{
    char buf[16];
    buf[strftime(buf, sizeof(buf), "%H:%M:%S", &ev->time)] = '\0';

    if (isatty(fileno(ev->sink))) {
        fprintf(ev->sink, "%s %s%-5s\x1b[0m \x1b[90m%s:%d:\x1b[0m ",
            buf, LEVEL_COLORS[ev->level], LEVEL_STRINGS[ev->level],
            ev->file, ev->line);
    } else {
        // 若stderr重定向到文件，则不使用ANSI转义序列
        fprintf(ev->sink, "%s %-5s %s:%d: ",
            buf, LEVEL_STRINGS[ev->level], ev->file, ev->line);
    }

    vfprintf(ev->sink, ev->fmt, ev->ap);
    fprintf(ev->sink, "\n");
    fflush(ev->sink);
}

static void log_file(LogEvent* ev)
{
    char buf[64];
    buf[strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &ev->time)] = '\0';
    fprintf(ev->sink, "%s %-5s %s:%d: ",
        buf, LEVEL_STRINGS[ev->level], ev->file, ev->line);

    vfprintf(ev->sink, ev->fmt, ev->ap);
    fprintf(ev->sink, "\n");
    fflush(ev->sink);
}

void log_setlock(LockFn fn, void* udata)
{
    Log.lockfn = fn;
    Log.udata = udata;
}

void log_setlevel(int level)
{
    // 日志级别最高位WARN，不能忽略WARN、ERROR、FATAL日志
    Log.level = (level >= LOG_WARN ? LOG_WARN : level);
}

void log_setquiet(bool quiet)
{
    Log.quiet = quiet;
}

int log_addsink(LogFn fn, void* sink, int level)
{
    for (int i = 0; i < MAX_SINKS; i++) {
        if (!Log.sinks[i].fn) {
            Log.sinks[i] = (LogSink) { fn, sink, level };
            return 0;
        }
    }
    return -1;
}

int log_addfile(FILE* fp, int level)
{
    return log_addsink(log_file, fp, level);
}

void log_log(int level, const char* file, int line, const char* fmt, ...)
{
    /* 创建对应的 LogEvent */
    LogEvent ev = {
        .fmt = fmt,
        .file = file,
        .line = line,
        .level = level,
    };

    lock(); // 输出日志前执行一些动作

    if (!Log.quiet && level >= Log.level) {
        init_event(&ev, stderr);
        va_start(ev.ap, fmt); // 初始化ev.ap
        log_terminal(&ev);
        va_end(ev.ap);
    }

    for (int i = 0; i < MAX_SINKS && Log.sinks[i].fn; i++) {
        LogSink* sink = &Log.sinks[i];
        if (level >= sink->level) {
            init_event(&ev, sink->sink);
            va_start(ev.ap, fmt);
            sink->fn(&ev);
            va_end(ev.ap);
        }
    }

    unlock(); // 输出日志后执行一些动作

    // 致命错误，调用abort()异常退出
    if (level == LOG_FATAL) {
        abort();
    }
}
