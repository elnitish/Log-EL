#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include "common.h"
#include "config.h"
#include "auth.h"
#include "http_server.h"
#include "ringbuf.h"
#include "collector_system.h"
#include "collector_processes.h"

/* Global state for signal handling */
static volatile int running = 1;
static http_server_t http_server;
static ringbuf_t *system_buffer = NULL;
static ringbuf_t *process_buffer = NULL;
static system_collector_t system_collector;
static process_collector_t process_collector;
static agent_context_t agent_ctx;  /* PHASE 1: Agent context */

/* Signal handler for graceful shutdown */
static void signal_handler(int signum) {
    printf("\nReceived signal %d, shutting down...\n", signum);
    running = 0;
}

/* Sampling thread function */
static void* sampling_thread(void *arg) {
    vmagent_config_t *config = (vmagent_config_t*)arg;
    
    /* Allocate snapshot buffer for process collection */
    process_sample_t *proc_samples = malloc(MAX_PROCESSES * sizeof(process_sample_t));
    if (!proc_samples) {
        log_error("Failed to allocate process snapshot buffer in sampling thread");
        return NULL;
    }
    
    while (running) {
        /* Collect system metrics */
        system_sample_t sample;
        if (collector_system_collect(&system_collector, &sample) == VMAGENT_OK) {
            ringbuf_push(system_buffer, &sample);
            collector_system_free_sample(&sample);
        } else {
            log_error("Failed to collect system metrics");
        }
        
        /* Collect process metrics using snapshot API */
        int proc_count, proc_total;
        if (collector_processes_collect(&process_collector, proc_samples, MAX_PROCESSES,
                                       &proc_count, &proc_total, &agent_ctx) == VMAGENT_OK) {
            /* Process collection successful - metrics stored in hash table */
            log_debug("Collected %d processes (total: %d)", proc_count, proc_total);
        } else {
            log_error("Failed to collect process metrics");
        }
        
        /* Sleep for configured interval */
        for (int i = 0; i < config->sample_interval_sec && running; i++) {
            sleep(1);
        }
    }
    
    free(proc_samples);
    return NULL;
}

int main(int argc, char *argv[]) {
    vmagent_config_t config;
    auth_context_t auth;
    pthread_t sampler_thread;
    
    printf("VM Agent v%s starting...\n", VMAGENT_VERSION);
    
    /* PHASE 1: Initialize logging */
    log_init();
    
    /* PHASE 1: Check privileges */
    if (check_privileges(&agent_ctx) != 0) {
        fprintf(stderr, "Failed to check privileges\n");
        return 1;
    }
    
    log_info("Running as %s user", agent_ctx.is_privileged ? "privileged" : "restricted");
    printf("Permission mode: %s\n", agent_ctx.is_privileged ? "privileged" : "restricted");
    
    /* Load configuration */
    const char *config_path = DEFAULT_CONFIG_FILE;
    if (argc > 1) {
        config_path = argv[1];
    }
    
    if (config_load(config_path, &config) != VMAGENT_OK) {
        log_warn("Failed to load config from %s, using defaults", config_path);
        fprintf(stderr, "Failed to load config from %s, using defaults\n", config_path);
        config_init_defaults(&config);
    }
    
    printf("Configuration loaded:\n");
    printf("  Bind: %s:%d\n", config.bind_address, config.port);
    printf("  Token file: %s\n", config.token_file);
    printf("  Sample interval: %d seconds\n", config.sample_interval_sec);
    printf("  History size: %d samples\n", config.history_size);
    
    /* Load authentication token */
    if (auth_load_token(config.token_file, &auth) != VMAGENT_OK) {
        log_error("Failed to load authentication token from %s", config.token_file);
        fprintf(stderr, "Failed to load authentication token from %s\n", config.token_file);
        fprintf(stderr, "Please create token file with: openssl rand -hex 32 > %s\n", config.token_file);
        fprintf(stderr, "And set permissions: chmod 600 %s\n", config.token_file);
        return 1;
    }
    
    log_info("Authentication token loaded");
    printf("Authentication token loaded\n");
    
    /* Initialize system collector */
    if (collector_system_init(&system_collector) != VMAGENT_OK) {
        log_error("Failed to initialize system collector");
        fprintf(stderr, "Failed to initialize system collector\n");
        return 1;
    }
    
    log_info("System collector initialized");
    printf("System collector initialized\n");
    
    /* PHASE 1: Initialize process collector with mutex */
    if (collector_processes_init(&process_collector) != VMAGENT_OK) {
        log_error("Failed to initialize process collector");
        fprintf(stderr, "Failed to initialize process collector\n");
        collector_system_destroy(&system_collector);
        return 1;
    }
    
    log_info("Process collector initialized");
    printf("Process collector initialized\n");
    
    /* Create ring buffers */
    system_buffer = ringbuf_create(config.history_size, sizeof(system_sample_t));
    if (!system_buffer) {
        log_error("Failed to create system ring buffer");
        fprintf(stderr, "Failed to create system ring buffer\n");
        collector_processes_destroy(&process_collector);
        collector_system_destroy(&system_collector);
        return 1;
    }
    
    process_buffer = ringbuf_create(config.history_size, 1024);  /* Stub buffer */
    if (!process_buffer) {
        log_error("Failed to create process ring buffer");
        fprintf(stderr, "Failed to create process ring buffer\n");
        ringbuf_destroy(system_buffer);
        collector_processes_destroy(&process_collector);
        collector_system_destroy(&system_collector);
        return 1;
    }
    
    log_info("Ring buffers created");
    printf("Ring buffers created\n");
    
    /* Setup signal handlers */
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    /* PHASE 1: Start HTTP server with agent context */
    if (http_server_start(&http_server, &config, &auth, system_buffer, process_buffer,
                         &process_collector, &agent_ctx) != VMAGENT_OK) {
        log_error("Failed to start HTTP server");
        fprintf(stderr, "Failed to start HTTP server\n");
        ringbuf_destroy(system_buffer);
        ringbuf_destroy(process_buffer);
        collector_processes_destroy(&process_collector);
        collector_system_destroy(&system_collector);
        return 1;
    }
    
    log_info("HTTP server started on %s:%d", config.bind_address, config.port);
    printf("HTTP server started on %s:%d\n", config.bind_address, config.port);
    
    /* Start sampling thread */
    if (pthread_create(&sampler_thread, NULL, sampling_thread, &config) != 0) {
        log_error("Failed to create sampling thread");
        fprintf(stderr, "Failed to create sampling thread\n");
        http_server_stop(&http_server);
        ringbuf_destroy(system_buffer);
        ringbuf_destroy(process_buffer);
        collector_processes_destroy(&process_collector);
        collector_system_destroy(&system_collector);
        return 1;
    }
    
    log_info("Sampling thread started");
    printf("Sampling thread started\n");
    printf("VM Agent is running. Press Ctrl+C to stop.\n");
    
    /* Wait for shutdown signal */
    pthread_join(sampler_thread, NULL);
    
    /* PHASE 1: Safe shutdown sequence */
    log_info("Shutting down VM Agent");
    printf("Stopping HTTP server...\n");
    http_server_stop(&http_server);
    
    printf("Cleaning up...\n");
    collector_system_destroy(&system_collector);
    collector_processes_destroy(&process_collector);
    ringbuf_destroy(system_buffer);
    ringbuf_destroy(process_buffer);
    
    log_info("VM Agent stopped");
    log_destroy();
    
    printf("VM Agent stopped\n");
    return 0;
}
