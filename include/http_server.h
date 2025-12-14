#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include <microhttpd.h>
#include "common.h"
#include "config.h"
#include "auth.h"
#include "ringbuf.h"
#include "collector_processes.h"

typedef struct {
    struct MHD_Daemon *daemon;
    vmagent_config_t *config;
    auth_context_t *auth;
    ringbuf_t *system_buffer;
    ringbuf_t *process_buffer;
    process_collector_t *process_collector;
    agent_context_t *agent_ctx;  /* PHASE 1: Agent context */
    time_t start_time;
} http_server_t;

/* Start HTTP server, returns 0 on success, -1 on error */
int http_server_start(http_server_t *server, vmagent_config_t *config, 
                      auth_context_t *auth, ringbuf_t *system_buffer,
                      ringbuf_t *process_buffer,
                      process_collector_t *process_collector,
                      agent_context_t *agent_ctx);

/* Stop HTTP server */
void http_server_stop(http_server_t *server);

#endif /* HTTP_SERVER_H */