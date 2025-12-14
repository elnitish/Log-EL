#include "http_server.h"
#include "collector_system.h"
#include "collector_processes.h"
#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <jansson.h>
#include <sys/resource.h>
#include <arpa/inet.h>
#include <netinet/in.h>

/* Helper to format ISO8601 timestamp */
static void format_iso8601(time_t timestamp, char *buf, size_t buf_size) {
    struct tm *tm_info = gmtime(&timestamp);
    strftime(buf, buf_size, "%Y-%m-%dT%H:%M:%SZ", tm_info);
}

/* Helper to create JSON from system sample */
static json_t* system_sample_to_json(const system_sample_t *sample, int sample_interval) {
    json_t *root = json_object();
    
    /* ISO8601 timestamp */
    char timestamp_str[32];
    format_iso8601(sample->timestamp, timestamp_str, sizeof(timestamp_str));
    json_object_set_new(root, "timestamp", json_string(timestamp_str));
    json_object_set_new(root, "sample_interval_seconds", json_integer(sample_interval));
    
    /* Data envelope */
    json_t *data = json_object();
    
    /* CPU total with percentages */
    json_t *cpu_total = json_object();
    json_object_set_new(cpu_total, "user", json_integer(sample->cpu_total.user));
    json_object_set_new(cpu_total, "nice", json_integer(sample->cpu_total.nice));
    json_object_set_new(cpu_total, "system", json_integer(sample->cpu_total.system));
    json_object_set_new(cpu_total, "idle", json_integer(sample->cpu_total.idle));
    json_object_set_new(cpu_total, "iowait", json_integer(sample->cpu_total.iowait));
    json_object_set_new(cpu_total, "irq", json_integer(sample->cpu_total.irq));
    json_object_set_new(cpu_total, "softirq", json_integer(sample->cpu_total.softirq));
    json_object_set_new(cpu_total, "steal", json_integer(sample->cpu_total.steal));
    json_object_set_new(cpu_total, "user_pct", json_real(sample->cpu_total_pct.user_pct));
    json_object_set_new(cpu_total, "system_pct", json_real(sample->cpu_total_pct.system_pct));
    json_object_set_new(cpu_total, "idle_pct", json_real(sample->cpu_total_pct.idle_pct));
    json_object_set_new(cpu_total, "iowait_pct", json_real(sample->cpu_total_pct.iowait_pct));
    json_object_set_new(cpu_total, "steal_pct", json_real(sample->cpu_total_pct.steal_pct));
    json_object_set_new(data, "cpu_total", cpu_total);
    
    /* CPU per-core with percentages */
    json_t *cpu_cores = json_array();
    for (int i = 0; i < sample->num_cores; i++) {
        json_t *core = json_object();
        json_object_set_new(core, "core", json_integer(i));
        json_object_set_new(core, "user", json_integer(sample->cpu_cores[i].user));
        json_object_set_new(core, "nice", json_integer(sample->cpu_cores[i].nice));
        json_object_set_new(core, "system", json_integer(sample->cpu_cores[i].system));
        json_object_set_new(core, "idle", json_integer(sample->cpu_cores[i].idle));
        json_object_set_new(core, "iowait", json_integer(sample->cpu_cores[i].iowait));
        json_object_set_new(core, "irq", json_integer(sample->cpu_cores[i].irq));
        json_object_set_new(core, "softirq", json_integer(sample->cpu_cores[i].softirq));
        json_object_set_new(core, "steal", json_integer(sample->cpu_cores[i].steal));
        json_object_set_new(core, "user_pct", json_real(sample->cpu_cores_pct[i].user_pct));
        json_object_set_new(core, "system_pct", json_real(sample->cpu_cores_pct[i].system_pct));
        json_object_set_new(core, "idle_pct", json_real(sample->cpu_cores_pct[i].idle_pct));
        json_object_set_new(core, "iowait_pct", json_real(sample->cpu_cores_pct[i].iowait_pct));
        json_object_set_new(core, "steal_pct", json_real(sample->cpu_cores_pct[i].steal_pct));
        json_array_append_new(cpu_cores, core);
    }
    json_object_set_new(data, "cpu_cores", cpu_cores);
    
    /* Memory with used_kb */
    json_t *memory = json_object();
    json_object_set_new(memory, "total_kb", json_integer(sample->mem_total));
    json_object_set_new(memory, "free_kb", json_integer(sample->mem_free));
    json_object_set_new(memory, "available_kb", json_integer(sample->mem_available));
    json_object_set_new(memory, "used_kb", json_integer(sample->mem_used));
    json_object_set_new(memory, "buffers_kb", json_integer(sample->mem_buffers));
    json_object_set_new(memory, "cached_kb", json_integer(sample->mem_cached));
    json_object_set_new(data, "memory", memory);
    
    /* Swap with used_kb */
    json_t *swap = json_object();
    json_object_set_new(swap, "total_kb", json_integer(sample->swap_total));
    json_object_set_new(swap, "free_kb", json_integer(sample->swap_free));
    json_object_set_new(swap, "used_kb", json_integer(sample->swap_used));
    json_object_set_new(data, "swap", swap);
    
    /* Load average */
    json_t *loadavg = json_object();
    json_object_set_new(loadavg, "1min", json_real(sample->loadavg_1));
    json_object_set_new(loadavg, "5min", json_real(sample->loadavg_5));
    json_object_set_new(loadavg, "15min", json_real(sample->loadavg_15));
    json_object_set_new(data, "loadavg", loadavg);
    
    /* Uptime */
    json_object_set_new(data, "uptime_seconds", json_real(sample->uptime_seconds));
    
    /* Process count */
    json_object_set_new(data, "num_processes", json_integer(sample->num_processes));
    
    /* Environment */
    json_object_set_new(data, "hostname", json_string(sample->hostname));
    json_object_set_new(data, "kernel_version", json_string(sample->kernel_version));
    json_object_set_new(data, "os_name", json_string(sample->os_name));
    json_object_set_new(data, "os_version", json_string(sample->os_version));
    
    json_object_set_new(root, "data", data);
    
    return root;
}

/* GET /system endpoint */
static int handle_system(http_server_t *server, struct MHD_Connection *connection,
                        const char *url, const char *method) {
    json_t *response;
    
    /* Check for history query parameter */
    const char *history_param = MHD_lookup_connection_value(connection, MHD_GET_ARGUMENT_KIND, "history");
    int show_history = (history_param && strcmp(history_param, "true") == 0);
    
    if (show_history) {
        /* Return all samples */
        void *samples[64];
        size_t count = ringbuf_get_all(server->system_buffer, samples);
        
        json_t *array = json_array();
        for (size_t i = 0; i < count; i++) {
            system_sample_t *sample = (system_sample_t*)samples[i];
            json_array_append_new(array, system_sample_to_json(sample, server->config->sample_interval_sec));
        }
        
        response = json_object();
        json_object_set_new(response, "samples", array);
        json_object_set_new(response, "count", json_integer(count));
    } else {
        /* Return latest sample */
        system_sample_t *latest = (system_sample_t*)ringbuf_get_latest(server->system_buffer);
        if (!latest) {
            response = json_object();
            json_object_set_new(response, "error", json_string("No samples available"));
        } else {
            response = system_sample_to_json(latest, server->config->sample_interval_sec);
        }
    }
    
    char *json_str = json_dumps(response, JSON_INDENT(2));
    json_decref(response);
    
    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(
        strlen(json_str), json_str, MHD_RESPMEM_MUST_FREE);
    MHD_add_response_header(mhd_response, "Content-Type", "application/json");
    
    int ret = MHD_queue_response(connection, MHD_HTTP_OK, mhd_response);
    MHD_destroy_response(mhd_response);
    
    return ret;
}

/* PHASE 2: Helper to create JSON from process sample */
static json_t* process_sample_to_json(const process_sample_t *proc) {
    json_t *obj = json_object();
    json_object_set_new(obj, "pid", json_integer(proc->pid));
    json_object_set_new(obj, "name", json_string(proc->name));
    json_object_set_new(obj, "cmdline", json_string(proc->cmdline));
    
    char state_str[2] = {proc->state, '\0'};
    json_object_set_new(obj, "state", json_string(state_str));
    
    json_object_set_new(obj, "cpu_percent", json_real(proc->cpu_percent));
    json_object_set_new(obj, "mem_kb", json_integer(proc->rss_kb));
    json_object_set_new(obj, "vsize_kb", json_integer(proc->vsize_bytes / 1024));
    json_object_set_new(obj, "num_threads", json_integer(proc->num_threads));
    json_object_set_new(obj, "uid", json_integer(proc->uid));
    json_object_set_new(obj, "gid", json_integer(proc->gid));
    
    return obj;
}

/* PHASE 2: GET /processes endpoint using snapshot API */
static int handle_processes(http_server_t *server, struct MHD_Connection *connection,
                           const char *url, const char *method) {
    /* Parse query parameters */
    const char *sort_param = MHD_lookup_connection_value(connection, MHD_GET_ARGUMENT_KIND, "sort");
    const char *limit_param = MHD_lookup_connection_value(connection, MHD_GET_ARGUMENT_KIND, "limit");
    
    int limit = limit_param ? atoi(limit_param) : server->config->top_processes;
    if (limit <= 0) limit = 20;
    if (limit > MAX_PROCESSES) limit = MAX_PROCESSES;
    
    int sort_by_cpu = (!sort_param || strcmp(sort_param, "cpu") == 0);
    
    /* PHASE 2: Allocate snapshot buffer */
    process_sample_t *samples = malloc(MAX_PROCESSES * sizeof(process_sample_t));
    if (!samples) {
        const char *error = "{\"error\": \"Out of memory\"}";
        struct MHD_Response *response = MHD_create_response_from_buffer(
            strlen(error), (void*)error, MHD_RESPMEM_PERSISTENT);
        MHD_add_response_header(response, "Content-Type", "application/json");
        int ret = MHD_queue_response(connection, MHD_HTTP_INTERNAL_SERVER_ERROR, response);
        MHD_destroy_response(response);
        return ret;
    }
    
    /* PHASE 2: Use snapshot API for thread-safe access */
    int count, total;
    if (process_collector_snapshot(server->process_collector, samples, MAX_PROCESSES,
                                   &count, &total, server->agent_ctx) != VMAGENT_OK) {
        free(samples);
        const char *error = "{\"error\": \"Failed to collect processes\"}";
        struct MHD_Response *response = MHD_create_response_from_buffer(
            strlen(error), (void*)error, MHD_RESPMEM_PERSISTENT);
        MHD_add_response_header(response, "Content-Type", "application/json");
        int ret = MHD_queue_response(connection, MHD_HTTP_INTERNAL_SERVER_ERROR, response);
        MHD_destroy_response(response);
        return ret;
    }
    
    /* Sort */
    qsort(samples, count, sizeof(process_sample_t),
          sort_by_cpu ? compare_processes_by_cpu : compare_processes_by_mem);
    
    /* Return top N */
    int return_count = MIN(count, limit);
    
    /* Build JSON response */
    char timestamp_str[32];
    time_t now = time(NULL);
    struct tm *tm_info = gmtime(&now);
    strftime(timestamp_str, sizeof(timestamp_str), "%Y-%m-%dT%H:%M:%SZ", tm_info);
    
    json_t *response = json_object();
    json_object_set_new(response, "timestamp", json_string(timestamp_str));
    json_object_set_new(response, "permission", 
                       json_string(server->agent_ctx->is_privileged ? "privileged" : "restricted"));
    json_object_set_new(response, "sort", json_string(sort_by_cpu ? "cpu" : "mem"));
    json_object_set_new(response, "limit", json_integer(limit));
    json_object_set_new(response, "count", json_integer(return_count));
    json_object_set_new(response, "total", json_integer(total));
    
    json_t *array = json_array();
    for (int i = 0; i < return_count; i++) {
        json_array_append_new(array, process_sample_to_json(&samples[i]));
    }
    json_object_set_new(response, "processes", array);
    
    free(samples);
    
    char *json_str = json_dumps(response, JSON_INDENT(2));
    json_decref(response);
    
    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(
        strlen(json_str), json_str, MHD_RESPMEM_MUST_FREE);
    MHD_add_response_header(mhd_response, "Content-Type", "application/json");
    
    int ret = MHD_queue_response(connection, MHD_HTTP_OK, mhd_response);
    MHD_destroy_response(mhd_response);
    
    return ret;
}

/* PHASE 2: GET /processes/:pid endpoint */
static int handle_process_by_pid(http_server_t *server, struct MHD_Connection *connection,
                                 const char *url, const char *method) {
    int pid = atoi(url + strlen("/processes/"));
    
    /* Allocate snapshot buffer */
    process_sample_t *samples = malloc(MAX_PROCESSES * sizeof(process_sample_t));
    if (!samples) {
        const char *error = "{\"error\": \"Out of memory\"}";
        struct MHD_Response *response = MHD_create_response_from_buffer(
            strlen(error), (void*)error, MHD_RESPMEM_PERSISTENT);
        MHD_add_response_header(response, "Content-Type", "application/json");
        int ret = MHD_queue_response(connection, MHD_HTTP_INTERNAL_SERVER_ERROR, response);
        MHD_destroy_response(response);
        return ret;
    }
    
    /* Get snapshot */
    int count, total;
    if (process_collector_snapshot(server->process_collector, samples, MAX_PROCESSES,
                                   &count, &total, server->agent_ctx) != VMAGENT_OK) {
        free(samples);
        const char *error = "{\"error\": \"Failed to collect processes\"}";
        struct MHD_Response *response = MHD_create_response_from_buffer(
            strlen(error), (void*)error, MHD_RESPMEM_PERSISTENT);
        MHD_add_response_header(response, "Content-Type", "application/json");
        int ret = MHD_queue_response(connection, MHD_HTTP_INTERNAL_SERVER_ERROR, response);
        MHD_destroy_response(response);
        return ret;
    }
    
    /* Find process */
    process_sample_t *found = NULL;
    for (int i = 0; i < count; i++) {
        if (samples[i].pid == pid) {
            found = &samples[i];
            break;
        }
    }
    
    if (!found) {
        free(samples);
        const char *error = "{\"error\": \"Process not found\"}";
        struct MHD_Response *response = MHD_create_response_from_buffer(
            strlen(error), (void*)error, MHD_RESPMEM_PERSISTENT);
        MHD_add_response_header(response, "Content-Type", "application/json");
        int ret = MHD_queue_response(connection, MHD_HTTP_NOT_FOUND, response);
        MHD_destroy_response(response);
        return ret;
    }
    
    json_t *response = process_sample_to_json(found);
    free(samples);
    
    char *json_str = json_dumps(response, JSON_INDENT(2));
    json_decref(response);
    
    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(
        strlen(json_str), json_str, MHD_RESPMEM_MUST_FREE);
    MHD_add_response_header(mhd_response, "Content-Type", "application/json");
    
    int ret = MHD_queue_response(connection, MHD_HTTP_OK, mhd_response);
    MHD_destroy_response(mhd_response);
    
    return ret;
}

/* PHASE 2: GET /health endpoint with cpu_model and permission */
static int handle_health(http_server_t *server, struct MHD_Connection *connection,
                        const char *url, const char *method) {
    struct rusage usage;
    getrusage(RUSAGE_SELF, &usage);
    
    time_t now = time(NULL);
    long uptime = now - server->start_time;
    
    json_t *response = json_object();
    json_object_set_new(response, "status", json_string("healthy"));
    json_object_set_new(response, "version", json_string(VMAGENT_VERSION));
    json_object_set_new(response, "uptime_seconds", json_integer(uptime));
    json_object_set_new(response, "sample_interval_seconds", json_integer(server->config->sample_interval_sec));
    json_object_set_new(response, "collectors_running", json_integer(1));
    json_object_set_new(response, "agent_rss_kb", json_integer(usage.ru_maxrss));
    json_object_set_new(response, "cpu_model", json_string("normalized"));
    json_object_set_new(response, "permission", 
                       json_string(server->agent_ctx->is_privileged ? "privileged" : "restricted"));
    
    /* Sample counts */
    void *samples[64];
    size_t system_count = ringbuf_get_all(server->system_buffer, samples);
    json_object_set_new(response, "system_samples_count", json_integer(system_count));
    
    char *json_str = json_dumps(response, JSON_INDENT(2));
    json_decref(response);
    
    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(
        strlen(json_str), json_str, MHD_RESPMEM_MUST_FREE);
    MHD_add_response_header(mhd_response, "Content-Type", "application/json");
    
    int ret = MHD_queue_response(connection, MHD_HTTP_OK, mhd_response);
    MHD_destroy_response(mhd_response);
    
    return ret;
}

/* Main request handler */
static int request_handler(void *cls, struct MHD_Connection *connection,
                          const char *url, const char *method,
                          const char *version, const char *upload_data,
                          size_t *upload_data_size, void **con_cls) {
    http_server_t *server = (http_server_t*)cls;
    
    /* Only handle GET requests */
    if (strcmp(method, "GET") != 0) {
        const char *error = "{\"error\": \"Method not allowed\"}";
        struct MHD_Response *response = MHD_create_response_from_buffer(
            strlen(error), (void*)error, MHD_RESPMEM_PERSISTENT);
        MHD_add_response_header(response, "Content-Type", "application/json");
        int ret = MHD_queue_response(connection, MHD_HTTP_METHOD_NOT_ALLOWED, response);
        MHD_destroy_response(response);
        return ret;
    }
    
    /* Check authentication */
    const char *auth_header = MHD_lookup_connection_value(connection, MHD_HEADER_KIND, "X-Auth-Token");
    if (!auth_validate_token(server->auth, auth_header)) {
        const char *error = "{\"error\": \"Unauthorized\"}";
        struct MHD_Response *response = MHD_create_response_from_buffer(
            strlen(error), (void*)error, MHD_RESPMEM_PERSISTENT);
        MHD_add_response_header(response, "Content-Type", "application/json");
        int ret = MHD_queue_response(connection, MHD_HTTP_UNAUTHORIZED, response);
        MHD_destroy_response(response);
        return ret;
    }
    
    /* PHASE 2: Route requests */
    if (strcmp(url, "/system") == 0) {
        return handle_system(server, connection, url, method);
    } else if (strcmp(url, "/processes") == 0) {
        return handle_processes(server, connection, url, method);
    } else if (strncmp(url, "/processes/", 11) == 0) {
        return handle_process_by_pid(server, connection, url, method);
    } else if (strcmp(url, "/health") == 0) {
        return handle_health(server, connection, url, method);
    } else {
        const char *error = "{\"error\": \"Not found\"}";
        struct MHD_Response *response = MHD_create_response_from_buffer(
            strlen(error), (void*)error, MHD_RESPMEM_PERSISTENT);
        MHD_add_response_header(response, "Content-Type", "application/json");
        int ret = MHD_queue_response(connection, MHD_HTTP_NOT_FOUND, response);
        MHD_destroy_response(response);
        return ret;
    }
}

/* PHASE 2: Start HTTP server with agent context */
int http_server_start(http_server_t *server, vmagent_config_t *config,
                     auth_context_t *auth, ringbuf_t *system_buffer,
                     ringbuf_t *process_buffer,
                     process_collector_t *process_collector,
                     agent_context_t *agent_ctx) {
    server->config = config;
    server->auth = auth;
    server->system_buffer = system_buffer;
    server->process_buffer = process_buffer;
    server->process_collector = process_collector;
    server->agent_ctx = agent_ctx;
    server->start_time = time(NULL);
    
    /* Parse bind address */
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(config->port);
    
    if (inet_pton(AF_INET, config->bind_address, &addr.sin_addr) != 1) {
        fprintf(stderr, "Invalid bind address: %s\n", config->bind_address);
        return VMAGENT_ERROR;
    }
    
    server->daemon = MHD_start_daemon(
        MHD_USE_THREAD_PER_CONNECTION,
        config->port,
        NULL, NULL,
        &request_handler, server,
        MHD_OPTION_SOCK_ADDR, &addr,
        MHD_OPTION_END
    );
    
    if (!server->daemon) {
        fprintf(stderr, "Failed to start HTTP server on %s:%d\n",
                config->bind_address, config->port);
        return VMAGENT_ERROR;
    }
    
    printf("HTTP server started on %s:%d\n", config->bind_address, config->port);
    return VMAGENT_OK;
}

void http_server_stop(http_server_t *server) {
    if (server->daemon) {
        MHD_stop_daemon(server->daemon);
        server->daemon = NULL;
    }
}
