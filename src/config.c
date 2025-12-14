#include "config.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void config_init_defaults(vmagent_config_t *config) {
    safe_strncpy(config->bind_address, "127.0.0.1", sizeof(config->bind_address));
    config->port = 9357;
    safe_strncpy(config->token_file, "/etc/vmagent/token", sizeof(config->token_file));
    config->sample_interval_sec = 5;
    config->history_size = 12;
    config->top_processes = 20;
}

/* Simple YAML parser for our minimal config file */
static int parse_config_line(const char *line, vmagent_config_t *config) {
    char key[128], value[256];
    
    /* Skip comments and empty lines */
    if (line[0] == '#' || line[0] == '\0' || line[0] == '\n') {
        return 0;
    }
    
    /* Parse key: value format */
    if (sscanf(line, " %127[^:]: \"%255[^\"]\"", key, value) == 2 ||
        sscanf(line, " %127[^:]: %255s", key, value) == 2) {
        
        if (strcmp(key, "bind_address") == 0) {
            safe_strncpy(config->bind_address, value, sizeof(config->bind_address));
        } else if (strcmp(key, "port") == 0) {
            config->port = atoi(value);
        } else if (strcmp(key, "token_file") == 0) {
            safe_strncpy(config->token_file, value, sizeof(config->token_file));
        } else if (strcmp(key, "sample_interval_sec") == 0) {
            config->sample_interval_sec = atoi(value);
        } else if (strcmp(key, "history_size") == 0) {
            config->history_size = atoi(value);
        } else if (strcmp(key, "top_processes") == 0) {
            config->top_processes = atoi(value);
        }
    }
    
    return 0;
}

int config_load(const char *config_path, vmagent_config_t *config) {
    FILE *fp = fopen(config_path, "r");
    if (!fp) {
        /* Config file not found, use defaults */
        config_init_defaults(config);
        return 0;
    }
    
    /* Start with defaults */
    config_init_defaults(config);
    
    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        parse_config_line(line, config);
    }
    
    fclose(fp);
    return 0;
}
