#include "collector_processes.h"
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <ctype.h>
#include <errno.h>

/* Hash function for PID */
static unsigned int hash_pid(int pid) {
    return (unsigned int)pid % PROCESS_HASH_SIZE;
}

/* Safe /proc/[pid]/stat parser - TOKEN-BASED, NO sscanf */
static int parse_proc_stat(int pid, process_sample_t *proc, long page_size) {
    char path[256];
    snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    
    FILE *fp = fopen(path, "r");
    if (!fp) return VMAGENT_ERROR;
    
    char line[2048];
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return VMAGENT_ERROR;
    }
    fclose(fp);
    
    /* Find comm field between parentheses */
    char *comm_start = strchr(line, '(');
    char *comm_end = strrchr(line, ')');
    if (!comm_start || !comm_end || comm_end <= comm_start) {
        return VMAGENT_ERROR;
    }
    
    /* Extract comm (process name) */
    size_t comm_len = comm_end - comm_start - 1;
    if (comm_len >= sizeof(proc->name)) comm_len = sizeof(proc->name) - 1;
    memcpy(proc->name, comm_start + 1, comm_len);
    proc->name[comm_len] = '\0';
    
    /* Tokenize fields after ') ' */
    char *fields = comm_end + 2;
    char *saveptr;
    char *token;
    int field_num = 0;
    
    /* Field mapping (after comm):
       0:state 1:ppid 2:pgrp 3:session 4:tty_nr 5:tpgid 6:flags
       7:minflt 8:cminflt 9:majflt 10:cmajflt
       11:utime 12:stime 13:cutime 14:cstime
       15:priority 16:nice 17:num_threads 18:itrealvalue
       19:starttime 20:vsize 21:rss
    */
    
    token = strtok_r(fields, " ", &saveptr);
    while (token != NULL && field_num < 22) {
        switch (field_num) {
            case 0:  /* state */
                proc->state = token[0];
                break;
            case 11: /* utime */
                proc->utime = strtoull(token, NULL, 10);
                break;
            case 12: /* stime */
                proc->stime = strtoull(token, NULL, 10);
                break;
            case 17: /* num_threads */
                proc->num_threads = (int)strtol(token, NULL, 10);
                break;
            case 19: /* starttime */
                proc->starttime = strtoull(token, NULL, 10);
                break;
            case 20: /* vsize */
                proc->vsize_bytes = strtoull(token, NULL, 10);
                break;
            case 21: /* rss */
                {
                    long rss_pages = strtol(token, NULL, 10);
                    proc->rss_kb = (unsigned long long)rss_pages * page_size / 1024;
                }
                break;
        }
        token = strtok_r(NULL, " ", &saveptr);
        field_num++;
    }
    
    /* Verify we got minimum required fields */
    if (field_num < 22) {
        log_debug("Failed to parse /proc/%d/stat (only %d fields)", pid, field_num);
        return VMAGENT_ERROR;
    }
    
    proc->pid = pid;
    proc->total_time = proc->utime + proc->stime;
    
    return VMAGENT_OK;
}

/* Parse cmdline with fallback - ALWAYS SUCCEEDS */
static int parse_proc_cmdline(int pid, process_sample_t *proc) {
    char path[256];
    snprintf(path, sizeof(path), "/proc/%d/cmdline", pid);
    
    FILE *fp = fopen(path, "r");
    if (fp) {
        size_t len = fread(proc->cmdline, 1, sizeof(proc->cmdline) - 1, fp);
        fclose(fp);
        
        if (len > 0) {
            /* Replace null bytes with spaces */
            for (size_t i = 0; i < len; i++) {
                if (proc->cmdline[i] == '\0') proc->cmdline[i] = ' ';
            }
            
            /* Trim trailing spaces */
            while (len > 0 && proc->cmdline[len-1] == ' ') {
                len--;
            }
            proc->cmdline[len] = '\0';
            return VMAGENT_OK;
        }
    }
    
    /* Cmdline empty or failed, fallback to /proc/[pid]/comm */
    snprintf(path, sizeof(path), "/proc/%d/comm", pid);
    fp = fopen(path, "r");
    if (fp) {
        if (fgets(proc->cmdline, sizeof(proc->cmdline), fp)) {
            /* Remove trailing newline */
            size_t clen = strlen(proc->cmdline);
            if (clen > 0 && proc->cmdline[clen-1] == '\n') {
                proc->cmdline[clen-1] = '\0';
            }
            fclose(fp);
            return VMAGENT_OK;
        }
        fclose(fp);
    }
    
    /* Final fallback: use name from stat */
    strncpy(proc->cmdline, proc->name, sizeof(proc->cmdline) - 1);
    proc->cmdline[sizeof(proc->cmdline) - 1] = '\0';
    
    return VMAGENT_OK;  /* Always succeeds */
}

/* Parse UID/GID from /proc/[pid]/status */
static int parse_proc_status(int pid, process_sample_t *proc, agent_context_t *ctx) {
    /* Initialize to -1 (restricted) */
    proc->uid = -1;
    proc->gid = -1;
    
    if (!ctx->is_privileged) {
        /* Skip parsing if not privileged */
        return VMAGENT_OK;
    }
    
    char path[256];
    snprintf(path, sizeof(path), "/proc/%d/status", pid);
    
    FILE *fp = fopen(path, "r");
    if (!fp) return VMAGENT_ERROR;
    
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "Uid:", 4) == 0) {
            sscanf(line, "Uid:\t%d", &proc->uid);
        } else if (strncmp(line, "Gid:", 4) == 0) {
            sscanf(line, "Gid:\t%d", &proc->gid);
        }
    }
    
    fclose(fp);
    return VMAGENT_OK;
}

/* Find previous sample in hash table by (pid, starttime) - MUST HOLD LOCK */
static hash_entry_t* find_prev_sample(process_collector_t *collector,
                                      int pid,
                                      unsigned long long starttime) {
    unsigned int hash = hash_pid(pid);
    hash_entry_t *entry = collector->buckets[hash];
    
    while (entry) {
        if (entry->pid == pid && entry->starttime == starttime) {
            return entry;
        }
        entry = entry->next;
    }
    
    return NULL;
}

/* Update hash table with current sample - MUST HOLD LOCK */
static void hash_table_update(process_collector_t *collector, const process_sample_t *sample) {
    unsigned int hash = hash_pid(sample->pid);
    hash_entry_t *entry = collector->buckets[hash];
    
    /* Search for existing entry with matching (pid, starttime) */
    while (entry && !(entry->pid == sample->pid && entry->starttime == sample->starttime)) {
        entry = entry->next;
    }
    
    if (entry) {
        /* Update existing */
        memcpy(&entry->sample, sample, sizeof(process_sample_t));
    } else {
        /* Insert new */
        hash_entry_t *new_entry = malloc(sizeof(hash_entry_t));
        if (new_entry) {
            new_entry->pid = sample->pid;
            new_entry->starttime = sample->starttime;
            memcpy(&new_entry->sample, sample, sizeof(process_sample_t));
            new_entry->next = collector->buckets[hash];
            collector->buckets[hash] = new_entry;
            collector->total_entries++;
        }
    }
}

/* Cleanup stale entries older than cutoff_time - MUST HOLD LOCK */
static void hash_table_cleanup_stale(process_collector_t *collector, double cutoff_time) {
    int removed = 0;
    for (int i = 0; i < PROCESS_HASH_SIZE; i++) {
        hash_entry_t **ptr = &collector->buckets[i];
        while (*ptr) {
            if ((*ptr)->sample.timestamp_monotonic < cutoff_time) {
                /* Remove stale entry */
                hash_entry_t *old = *ptr;
                *ptr = old->next;
                free(old);
                collector->total_entries--;
                removed++;
            } else {
                ptr = &(*ptr)->next;
            }
        }
    }
    
    if (removed > 0) {
        log_debug("Evicted %d stale entries from hash table", removed);
    }
}

/* Calculate CPU percentages using previous samples - MUST HOLD LOCK */
static void calculate_cpu_percentages(process_collector_t *collector,
                                      process_sample_t *samples,
                                      int count,
                                      double curr_time) {
    if (collector->prev_wall_time == 0.0) {
        /* First sample, no previous data */
        for (int i = 0; i < count; i++) {
            samples[i].cpu_percent = 0.0;
        }
        return;
    }
    
    double wall_delta = curr_time - collector->prev_wall_time;
    if (wall_delta <= 0.0) wall_delta = 1.0;
    
    for (int i = 0; i < count; i++) {
        /* Look up previous sample by (pid, starttime) */
        hash_entry_t *entry = find_prev_sample(collector, 
                                               samples[i].pid,
                                               samples[i].starttime);
        
        if (!entry) {
            /* New process or PID reused */
            samples[i].cpu_percent = 0.0;
            continue;
        }
        
        /* Calculate CPU time delta in seconds */
        unsigned long long time_ticks_delta = samples[i].total_time - entry->sample.total_time;
        double cpu_time_sec = (double)time_ticks_delta / collector->clk_tck;
        
        /* Normalize to 0-100% by dividing by num_cores */
        samples[i].cpu_percent = (cpu_time_sec / wall_delta / collector->num_cores) * 100.0;
        
        /* Clamp to [0.0, 100.0] */
        if (samples[i].cpu_percent < 0.0) samples[i].cpu_percent = 0.0;
        if (samples[i].cpu_percent > 100.0) samples[i].cpu_percent = 100.0;
    }
}

int collector_processes_init(process_collector_t *collector) {
    memset(collector, 0, sizeof(process_collector_t));
    
    collector->num_cores = sysconf(_SC_NPROCESSORS_ONLN);
    collector->clk_tck = sysconf(_SC_CLK_TCK);
    collector->page_size = sysconf(_SC_PAGESIZE);
    
    if (collector->num_cores <= 0) collector->num_cores = 1;
    if (collector->clk_tck <= 0) collector->clk_tck = 100;
    if (collector->page_size <= 0) collector->page_size = 4096;
    
    /* Initialize mutex */
    if (pthread_mutex_init(&collector->lock, NULL) != 0) {
        log_error("Failed to initialize process collector mutex");
        return VMAGENT_ERROR;
    }
    
    log_info("Process collector initialized (cores=%d, clk_tck=%ld, page_size=%ld)",
             collector->num_cores, collector->clk_tck, collector->page_size);
    
    return VMAGENT_OK;
}

int collector_processes_collect(process_collector_t *collector,
                                process_sample_t *samples,
                                int max_count,
                                int *out_count,
                                int *out_total,
                                agent_context_t *ctx) {
    DIR *proc_dir = opendir("/proc");
    if (!proc_dir) {
        log_error("Failed to open /proc: %s", strerror(errno));
        return VMAGENT_ERROR;
    }
    
    struct dirent *entry;
    int count = 0;
    int total_pids = 0;
    double now = get_monotonic_time();
    
    while ((entry = readdir(proc_dir)) != NULL) {
        /* Check if directory name is a PID */
        if (!isdigit(entry->d_name[0])) continue;
        
        total_pids++;
        
        if (count >= max_count) {
            /* Truncate - continue counting for warning */
            continue;
        }
        
        int pid = atoi(entry->d_name);
        process_sample_t *proc = &samples[count];
        memset(proc, 0, sizeof(process_sample_t));
        
        /* Parse /proc/[pid]/stat */
        if (parse_proc_stat(pid, proc, collector->page_size) != VMAGENT_OK) {
            /* Process exited or parsing failed, skip */
            continue;
        }
        
        /* Parse cmdline with fallback - always succeeds */
        parse_proc_cmdline(pid, proc);
        
        /* Parse UID/GID from status */
        parse_proc_status(pid, proc, ctx);
        
        proc->timestamp_monotonic = now;
        count++;
    }
    
    closedir(proc_dir);
    
    if (total_pids > max_count) {
        log_warn("Process count (%d) exceeds capacity (%d), truncated %d processes",
                 total_pids, max_count, total_pids - max_count);
    }
    
    /* CRITICAL SECTION - must hold lock for hash table operations */
    pthread_mutex_lock(&collector->lock);
    
    /* Calculate CPU percentages */
    calculate_cpu_percentages(collector, samples, count, now);
    
    /* Update hash table with current samples */
    for (int i = 0; i < count; i++) {
        hash_table_update(collector, &samples[i]);
    }
    
    /* Cleanup stale entries (older than 60 seconds) */
    hash_table_cleanup_stale(collector, now - 60.0);
    
    /* Update wall time */
    collector->prev_wall_time = now;
    
    /* Log hash table stats */
    double load_factor = (double)collector->total_entries / PROCESS_HASH_SIZE;
    if (load_factor > 5.0) {
        log_warn("Hash table load factor high: %.2f (entries=%d)",
                 load_factor, collector->total_entries);
    }
    
    pthread_mutex_unlock(&collector->lock);
    /* END CRITICAL SECTION */
    
    *out_count = count;
    *out_total = total_pids;
    
    return VMAGENT_OK;
}

/* Thread-safe snapshot for HTTP handlers */
int process_collector_snapshot(process_collector_t *collector,
                               process_sample_t *out,
                               int max_count,
                               int *out_count,
                               int *out_total,
                               agent_context_t *ctx) {
    /* Call collect directly - it will handle its own locking */
    return collector_processes_collect(collector, out, max_count, 
                                      out_count, out_total, ctx);
}

void collector_processes_destroy(process_collector_t *collector) {
    /* Save count before freeing */
    int freed_count = collector->total_entries;
    
    for (int i = 0; i < PROCESS_HASH_SIZE; i++) {
        hash_entry_t *entry = collector->buckets[i];
        while (entry) {
            hash_entry_t *next = entry->next;
            free(entry);
            entry = next;
        }
    }
    
    /* Destroy mutex */
    pthread_mutex_destroy(&collector->lock);
    
    log_info("Process collector destroyed (freed %d hash entries)", freed_count);
    memset(collector, 0, sizeof(process_collector_t));
}

/* Sorting functions */
int compare_processes_by_cpu(const void *a, const void *b) {
    const process_sample_t *pa = (const process_sample_t*)a;
    const process_sample_t *pb = (const process_sample_t*)b;
    if (pb->cpu_percent > pa->cpu_percent) return 1;
    if (pb->cpu_percent < pa->cpu_percent) return -1;
    return 0;
}

int compare_processes_by_mem(const void *a, const void *b) {
    const process_sample_t *pa = (const process_sample_t*)a;
    const process_sample_t *pb = (const process_sample_t*)b;
    if (pb->rss_kb > pa->rss_kb) return 1;
    if (pb->rss_kb < pa->rss_kb) return -1;
    return 0;
}
