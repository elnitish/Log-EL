#ifndef COLLECTOR_SYSTEM_H
#define COLLECTOR_SYSTEM_H

#include "common.h"
#include <time.h>
#include <stdint.h>

/* CPU metrics per core */
typedef struct {
    uint64_t user;
    uint64_t nice;
    uint64_t system;
    uint64_t idle;
    uint64_t iowait;
    uint64_t irq;
    uint64_t softirq;
    uint64_t steal;
    uint64_t guest;
    uint64_t guest_nice;
} cpu_stats_t;

/* CPU percentages (computed from deltas) */
typedef struct {
    double user_pct;
    double system_pct;
    double idle_pct;
    double iowait_pct;
    double steal_pct;
} cpu_percent_t;

/* System metrics sample */
typedef struct {
    time_t timestamp;
    
    /* CPU metrics */
    cpu_stats_t cpu_total;
    cpu_percent_t cpu_total_pct;
    cpu_stats_t *cpu_cores;
    cpu_percent_t *cpu_cores_pct;
    int num_cores;
    
    /* Memory metrics (in KB) */
    uint64_t mem_total;
    uint64_t mem_free;
    uint64_t mem_available;
    uint64_t mem_buffers;
    uint64_t mem_cached;
    uint64_t mem_used;  /* Computed: total - free */
    
    /* Swap metrics (in KB) */
    uint64_t swap_total;
    uint64_t swap_free;
    uint64_t swap_used;  /* Computed: total - free */
    
    /* Load average */
    double loadavg_1;
    double loadavg_5;
    double loadavg_15;
    
    /* Uptime */
    double uptime_seconds;
    
    /* Process count */
    int num_processes;
    
    /* Environment */
    char hostname[MAX_HOSTNAME_LEN];
    char kernel_version[128];
    char os_name[128];
    char os_version[128];
} system_sample_t;

/* Collector context (stores previous sample for delta calculation) */
typedef struct {
    system_sample_t prev_sample;
    int has_prev;
} system_collector_t;

/* Initialize system collector */
int collector_system_init(system_collector_t *collector);

/* Collect system metrics, returns 0 on success, -1 on error */
int collector_system_collect(system_collector_t *collector, system_sample_t *sample);

/* Free resources in system sample */
void collector_system_free_sample(system_sample_t *sample);

/* Destroy collector */
void collector_system_destroy(system_collector_t *collector);

#endif /* COLLECTOR_SYSTEM_H */
