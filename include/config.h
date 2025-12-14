#ifndef CONFIG_H
#define CONFIG_H

#include <stddef.h>

typedef struct {
    char bind_address[64];
    int port;
    char token_file[256];
    int sample_interval_sec;
    int history_size;
    int top_processes;
} vmagent_config_t;

/* Load configuration from file, returns 0 on success, -1 on error */
int config_load(const char *config_path, vmagent_config_t *config);

/* Initialize config with default values */
void config_init_defaults(vmagent_config_t *config);

#endif /* CONFIG_H */
