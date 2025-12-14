#ifndef COLLECTOR_PROCESSES_H
#define COLLECTOR_PROCESSES_H

#include "common.h"
#include <time.h>
#include <stdint.h>
#include <pthread.h>

/* Process sample structure */
typedef struct {
    int pid;
    char name[256];                    /* From comm field in stat */
    char cmdline[1024];                /* From /proc/[pid]/cmdline or /proc/[pid]/comm */
    char state;                        /* R, S, D, Z, T, etc. */
    
    /* CPU metrics */
    unsigned long long utime;          /* User mode jiffies */
    unsigned long long stime;          /* Kernel mode jiffies */
    unsigned long long starttime;      /* Field 22: boot time in jiffies */
    unsigned long long total_time;     /* utime + stime */
    double cpu_percent;                /* Normalized 0-100% */
    
    /* Memory metrics */
    unsigned long long vsize_bytes;    /* Virtual memory size in bytes */
    unsigned long long rss_kb;         /* Resident set size in KB */
    
    /* Other */
    int num_threads;
    int uid;                           /* -1 if restricted */
    int gid;                           /* -1 if restricted */
    
    double timestamp_monotonic;        /* CLOCK_MONOTONIC timestamp */
} process_sample_t;

/* Hash table for tracking previous samples */
#define PROCESS_HASH_SIZE 1024

typedef struct hash_entry {
    int pid;
    unsigned long long starttime;      /* PID reuse protection */
    process_sample_t sample;
    struct hash_entry *next;
} hash_entry_t;

typedef struct {
    hash_entry_t *buckets[PROCESS_HASH_SIZE];
    int total_entries;
    int num_cores;
    long clk_tck;
    long page_size;
    double prev_wall_time;             /* CLOCK_MONOTONIC time */
    pthread_mutex_t lock;              /* Thread safety */
} process_collector_t;

/* Initialize process collector */
int collector_processes_init(process_collector_t *collector);

/* Collect process metrics (internal - must hold lock) */
int collector_processes_collect(process_collector_t *collector,
                                process_sample_t *samples,
                                int max_count,
                                int *out_count,
                                int *out_total,
                                agent_context_t *ctx);

/* Thread-safe snapshot for HTTP handlers */
int process_collector_snapshot(process_collector_t *collector,
                               process_sample_t *out,
                               int max_count,
                               int *out_count,
                               int *out_total,
                               agent_context_t *ctx);

/* Destroy collector and free resources */
void collector_processes_destroy(process_collector_t *collector);

/* Sorting functions */
int compare_processes_by_cpu(const void *a, const void *b);
int compare_processes_by_mem(const void *a, const void *b);

#endif /* COLLECTOR_PROCESSES_H */
