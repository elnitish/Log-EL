#include "utils.h"
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <stdarg.h>

/* Safe string copy */
void safe_strncpy(char *dest, const char *src, size_t dest_size) {
    if (!dest || !src || dest_size == 0) return;
    
    strncpy(dest, src, dest_size - 1);
    dest[dest_size - 1] = '\0';
}

/* Trim whitespace */
char* trim_whitespace(char *str) {
    if (!str) return NULL;
    
    /* Trim leading */
    while (isspace((unsigned char)*str)) str++;
    
    if (*str == '\0') return str;
    
    /* Trim trailing */
    char *end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
    
    return str;
}

/* Read entire file into buffer */
ssize_t read_file(const char *path, char *buffer, size_t buffer_size) {
    FILE *fp = fopen(path, "r");
    if (!fp) return -1;
    
    size_t bytes_read = fread(buffer, 1, buffer_size - 1, fp);
    buffer[bytes_read] = '\0';
    
    fclose(fp);
    return bytes_read;
}

/* Logging infrastructure */
typedef struct {
    time_t last_log_time;
    int suppressed_count;
} rate_limiter_t;

static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
static rate_limiter_t rate_limiters[256];

/* Simple hash for message format string */
static unsigned int hash_string(const char *str) {
    unsigned int hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash;
}

void log_init(void) {
    memset(rate_limiters, 0, sizeof(rate_limiters));
}

void log_destroy(void) {
    /* Nothing to clean up */
}

void log_message(log_level_t level, const char *fmt, ...) {
    /* Hash message for rate limiting */
    unsigned int hash = hash_string(fmt) % 256;
    rate_limiter_t *rl = &rate_limiters[hash];
    
    pthread_mutex_lock(&log_mutex);
    
    time_t now = time(NULL);
    if (now - rl->last_log_time < 60 && level != LOG_ERROR) {
        /* Rate limit: max 1 per minute per message type (except errors) */
        rl->suppressed_count++;
        pthread_mutex_unlock(&log_mutex);
        return;
    }
    
    /* Log message */
    const char *level_str[] = {"DEBUG", "INFO", "WARN", "ERROR"};
    fprintf(stderr, "[%s] ", level_str[level]);
    
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fprintf(stderr, "\n");
    
    if (rl->suppressed_count > 0) {
        fprintf(stderr, "[INFO] Suppressed %d similar messages in last 60s\n",
                rl->suppressed_count);
    }
    
    rl->last_log_time = now;
    rl->suppressed_count = 0;
    
    pthread_mutex_unlock(&log_mutex);
}

/* Privilege detection */
int check_privileges(agent_context_t *ctx) {
    ctx->is_privileged = (geteuid() == 0);
    return 0;
}
