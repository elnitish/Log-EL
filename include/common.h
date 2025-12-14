#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <pthread.h>

/* Version information */
#define VMAGENT_VERSION "1.0.0"
#define VMAGENT_BUILD_DATE __DATE__

/* Default configuration values */
#define DEFAULT_BIND_ADDRESS "127.0.0.1"
#define DEFAULT_PORT 9357
#define DEFAULT_TOKEN_FILE "/etc/vmagent/token"
#define DEFAULT_CONFIG_FILE "/etc/vmagent/config.yaml"
#define DEFAULT_SAMPLE_INTERVAL 5
#define DEFAULT_HISTORY_SIZE 12
#define DEFAULT_TOP_PROCESSES 20

/* Buffer sizes */
#define MAX_PATH_LEN 256
#define MAX_HOSTNAME_LEN 256
#define MAX_TOKEN_LEN 256
#define PROC_BUF_SIZE 4096
#define MAX_PROCESSES 1024

/* Return codes */
#define VMAGENT_OK 0
#define VMAGENT_ERROR -1

/* Utility macros */
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* Agent context for privilege detection */
typedef struct {
    int is_privileged;
} agent_context_t;

/* Logging infrastructure */
typedef enum {
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR
} log_level_t;

/* Thread-safe, rate-limited logging */
void log_message(log_level_t level, const char *fmt, ...);
void log_init(void);
void log_destroy(void);

/* Convenience macros */
#define log_debug(...) log_message(LOG_DEBUG, __VA_ARGS__)
#define log_info(...)  log_message(LOG_INFO, __VA_ARGS__)
#define log_warn(...)  log_message(LOG_WARN, __VA_ARGS__)
#define log_error(...) log_message(LOG_ERROR, __VA_ARGS__)

/* Monotonic time helpers */
static inline double get_monotonic_time(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

/* Privilege detection */
int check_privileges(agent_context_t *ctx);

#endif /* COMMON_H */
