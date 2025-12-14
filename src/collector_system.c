#include "collector_system.h"
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <dirent.h>
#include <ctype.h>

/* Calculate CPU percentages from deltas */
static void calculate_cpu_percentages(const cpu_stats_t *prev, const cpu_stats_t *curr, cpu_percent_t *pct) {
    uint64_t prev_total = prev->user + prev->nice + prev->system + prev->idle + 
                          prev->iowait + prev->irq + prev->softirq + prev->steal +
                          prev->guest + prev->guest_nice;
    uint64_t curr_total = curr->user + curr->nice + curr->system + curr->idle + 
                          curr->iowait + curr->irq + curr->softirq + curr->steal +
                          curr->guest + curr->guest_nice;
    
    uint64_t total_delta = curr_total - prev_total;
    
    if (total_delta == 0) {
        /* No time elapsed, set to zero */
        pct->user_pct = 0.0;
        pct->system_pct = 0.0;
        pct->idle_pct = 100.0;
        pct->iowait_pct = 0.0;
        pct->steal_pct = 0.0;
        return;
    }
    
    uint64_t user_delta = curr->user - prev->user;
    uint64_t system_delta = curr->system - prev->system;
    uint64_t idle_delta = curr->idle - prev->idle;
    uint64_t iowait_delta = curr->iowait - prev->iowait;
    uint64_t steal_delta = curr->steal - prev->steal;
    
    pct->user_pct = (double)user_delta / total_delta * 100.0;
    pct->system_pct = (double)system_delta / total_delta * 100.0;
    pct->idle_pct = (double)idle_delta / total_delta * 100.0;
    pct->iowait_pct = (double)iowait_delta / total_delta * 100.0;
    pct->steal_pct = (double)steal_delta / total_delta * 100.0;
}

/* Parse /proc/stat for CPU metrics */
static int parse_cpu_stats(cpu_stats_t *cpu_total, cpu_stats_t **cpu_cores, int *num_cores) {
    FILE *fp = fopen("/proc/stat", "r");
    if (!fp) {
        return VMAGENT_ERROR;
    }
    
    char line[512];
    int core_count = 0;
    int core_capacity = 16;
    cpu_stats_t *cores = malloc(core_capacity * sizeof(cpu_stats_t));
    
    if (!cores) {
        fclose(fp);
        return VMAGENT_ERROR;
    }
    
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "cpu ", 4) == 0) {
            /* Total CPU stats - zero-initialize to handle missing fields */
            memset(cpu_total, 0, sizeof(cpu_stats_t));
            sscanf(line, "cpu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                   &cpu_total->user, &cpu_total->nice, &cpu_total->system,
                   &cpu_total->idle, &cpu_total->iowait, &cpu_total->irq,
                   &cpu_total->softirq, &cpu_total->steal,
                   &cpu_total->guest, &cpu_total->guest_nice);
        } else if (strncmp(line, "cpu", 3) == 0 && isdigit(line[3])) {
            /* Per-core stats */
            if (core_count >= core_capacity) {
                core_capacity *= 2;
                cpu_stats_t *new_cores = realloc(cores, core_capacity * sizeof(cpu_stats_t));
                if (!new_cores) {
                    free(cores);
                    fclose(fp);
                    return VMAGENT_ERROR;
                }
                cores = new_cores;
            }
            
            /* Zero-initialize to handle missing guest/guest_nice fields */
            memset(&cores[core_count], 0, sizeof(cpu_stats_t));
            sscanf(line, "cpu%*d %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                   &cores[core_count].user, &cores[core_count].nice,
                   &cores[core_count].system, &cores[core_count].idle,
                   &cores[core_count].iowait, &cores[core_count].irq,
                   &cores[core_count].softirq, &cores[core_count].steal,
                   &cores[core_count].guest, &cores[core_count].guest_nice);
            core_count++;
        } else {
            /* Stop at first non-CPU line */
            break;
        }
    }
    
    fclose(fp);
    
    *cpu_cores = cores;
    *num_cores = core_count;
    return VMAGENT_OK;
}

/* Parse /proc/meminfo for memory metrics */
static int parse_meminfo(system_sample_t *sample) {
    FILE *fp = fopen("/proc/meminfo", "r");
    if (!fp) {
        return VMAGENT_ERROR;
    }
    
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        char key[64];
        uint64_t value;
        
        if (sscanf(line, "%63s %llu", key, &value) == 2) {
            if (strcmp(key, "MemTotal:") == 0) {
                sample->mem_total = value;
            } else if (strcmp(key, "MemFree:") == 0) {
                sample->mem_free = value;
            } else if (strcmp(key, "MemAvailable:") == 0) {
                sample->mem_available = value;
            } else if (strcmp(key, "Buffers:") == 0) {
                sample->mem_buffers = value;
            } else if (strcmp(key, "Cached:") == 0) {
                sample->mem_cached = value;
            } else if (strcmp(key, "SwapTotal:") == 0) {
                sample->swap_total = value;
            } else if (strcmp(key, "SwapFree:") == 0) {
                sample->swap_free = value;
            }
        }
    }
    
    /* Compute derived values */
    sample->mem_used = sample->mem_total - sample->mem_available;
    sample->swap_used = sample->swap_total - sample->swap_free;
    
    fclose(fp);
    return VMAGENT_OK;
}

/* Parse /proc/loadavg for load averages */
static int parse_loadavg(system_sample_t *sample) {
    FILE *fp = fopen("/proc/loadavg", "r");
    if (!fp) {
        return VMAGENT_ERROR;
    }
    
    fscanf(fp, "%lf %lf %lf", &sample->loadavg_1, &sample->loadavg_5, &sample->loadavg_15);
    fclose(fp);
    return VMAGENT_OK;
}

/* Parse /proc/uptime for system uptime */
static int parse_uptime(system_sample_t *sample) {
    FILE *fp = fopen("/proc/uptime", "r");
    if (!fp) {
        return VMAGENT_ERROR;
    }
    
    fscanf(fp, "%lf", &sample->uptime_seconds);
    fclose(fp);
    return VMAGENT_OK;
}

/* Count processes in /proc */
static int count_processes(void) {
    DIR *dir = opendir("/proc");
    if (!dir) {
        return -1;
    }
    
    int count = 0;
    struct dirent *entry;
    
    while ((entry = readdir(dir)) != NULL) {
        /* Check if directory name is a number (PID) */
        if (entry->d_type == DT_DIR && isdigit(entry->d_name[0])) {
            count++;
        }
    }
    
    closedir(dir);
    return count;
}

/* Parse /etc/os-release for OS name and version */
static int parse_os_release(system_sample_t *sample) {
    FILE *fp = fopen("/etc/os-release", "r");
    if (!fp) {
        /* Fallback to empty strings */
        sample->os_name[0] = '\0';
        sample->os_version[0] = '\0';
        return VMAGENT_ERROR;
    }
    
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "NAME=", 5) == 0) {
            /* Extract value between quotes */
            char *start = strchr(line, '"');
            if (start) {
                start++;
                char *end = strchr(start, '"');
                if (end) {
                    size_t len = MIN(end - start, sizeof(sample->os_name) - 1);
                    strncpy(sample->os_name, start, len);
                    sample->os_name[len] = '\0';
                }
            }
        } else if (strncmp(line, "VERSION=", 8) == 0) {
            char *start = strchr(line, '"');
            if (start) {
                start++;
                char *end = strchr(start, '"');
                if (end) {
                    size_t len = MIN(end - start, sizeof(sample->os_version) - 1);
                    strncpy(sample->os_version, start, len);
                    sample->os_version[len] = '\0';
                }
            }
        }
    }
    
    fclose(fp);
    return VMAGENT_OK;
}

/* Get hostname and kernel version */
static int get_system_info(system_sample_t *sample) {
    struct utsname uts;
    if (uname(&uts) != 0) {
        return VMAGENT_ERROR;
    }
    
    strncpy(sample->hostname, uts.nodename, sizeof(sample->hostname) - 1);
    sample->hostname[sizeof(sample->hostname) - 1] = '\0';
    
    strncpy(sample->kernel_version, uts.release, sizeof(sample->kernel_version) - 1);
    sample->kernel_version[sizeof(sample->kernel_version) - 1] = '\0';
    
    return VMAGENT_OK;
}

int collector_system_init(system_collector_t *collector) {
    memset(collector, 0, sizeof(system_collector_t));
    collector->has_prev = 0;
    return VMAGENT_OK;
}

int collector_system_collect(system_collector_t *collector, system_sample_t *sample) {
    memset(sample, 0, sizeof(system_sample_t));
    
    sample->timestamp = time(NULL);
    
    /* Collect CPU stats */
    if (parse_cpu_stats(&sample->cpu_total, &sample->cpu_cores, &sample->num_cores) != VMAGENT_OK) {
        fprintf(stderr, "Failed to parse CPU stats\n");
        return VMAGENT_ERROR;
    }
    
    /* Allocate per-core percentages */
    sample->cpu_cores_pct = calloc(sample->num_cores, sizeof(cpu_percent_t));
    if (!sample->cpu_cores_pct) {
        collector_system_free_sample(sample);
        return VMAGENT_ERROR;
    }
    
    /* Calculate CPU percentages if we have a previous sample */
    if (collector->has_prev) {
        calculate_cpu_percentages(&collector->prev_sample.cpu_total, 
                                 &sample->cpu_total, 
                                 &sample->cpu_total_pct);
        
        /* Per-core percentages */
        int cores_to_calc = MIN(sample->num_cores, collector->prev_sample.num_cores);
        for (int i = 0; i < cores_to_calc; i++) {
            calculate_cpu_percentages(&collector->prev_sample.cpu_cores[i],
                                     &sample->cpu_cores[i],
                                     &sample->cpu_cores_pct[i]);
        }
    } else {
        /* First sample, set percentages to zero */
        memset(&sample->cpu_total_pct, 0, sizeof(cpu_percent_t));
        sample->cpu_total_pct.idle_pct = 100.0;
        for (int i = 0; i < sample->num_cores; i++) {
            memset(&sample->cpu_cores_pct[i], 0, sizeof(cpu_percent_t));
            sample->cpu_cores_pct[i].idle_pct = 100.0;
        }
    }
    
    /* Collect memory stats */
    if (parse_meminfo(sample) != VMAGENT_OK) {
        fprintf(stderr, "Failed to parse memory info\n");
        collector_system_free_sample(sample);
        return VMAGENT_ERROR;
    }
    
    /* Collect load average */
    if (parse_loadavg(sample) != VMAGENT_OK) {
        fprintf(stderr, "Failed to parse load average\n");
        collector_system_free_sample(sample);
        return VMAGENT_ERROR;
    }
    
    /* Collect uptime */
    if (parse_uptime(sample) != VMAGENT_OK) {
        fprintf(stderr, "Failed to parse uptime\n");
        collector_system_free_sample(sample);
        return VMAGENT_ERROR;
    }
    
    /* Count processes */
    sample->num_processes = count_processes();
    if (sample->num_processes < 0) {
        fprintf(stderr, "Failed to count processes\n");
        sample->num_processes = 0;
    }
    
    /* Get system info */
    if (get_system_info(sample) != VMAGENT_OK) {
        fprintf(stderr, "Failed to get system info\n");
        strncpy(sample->hostname, "unknown", sizeof(sample->hostname));
        strncpy(sample->kernel_version, "unknown", sizeof(sample->kernel_version));
    }
    
    /* Parse OS release */
    parse_os_release(sample);
    
    /* Store current sample as previous for next iteration */
    if (collector->has_prev) {
        collector_system_free_sample(&collector->prev_sample);
    }
    
    /* Deep copy current sample to prev_sample */
    memcpy(&collector->prev_sample, sample, sizeof(system_sample_t));
    collector->prev_sample.cpu_cores = malloc(sample->num_cores * sizeof(cpu_stats_t));
    if (collector->prev_sample.cpu_cores) {
        memcpy(collector->prev_sample.cpu_cores, sample->cpu_cores, 
               sample->num_cores * sizeof(cpu_stats_t));
    }
    collector->prev_sample.cpu_cores_pct = NULL;  /* Don't need to copy percentages */
    collector->has_prev = 1;
    
    return VMAGENT_OK;
}

void collector_system_free_sample(system_sample_t *sample) {
    if (sample->cpu_cores) {
        free(sample->cpu_cores);
        sample->cpu_cores = NULL;
    }
    if (sample->cpu_cores_pct) {
        free(sample->cpu_cores_pct);
        sample->cpu_cores_pct = NULL;
    }
}

void collector_system_destroy(system_collector_t *collector) {
    if (collector->has_prev) {
        collector_system_free_sample(&collector->prev_sample);
    }
}
