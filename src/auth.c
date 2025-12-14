#include "auth.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>

int auth_load_token(const char *token_file, auth_context_t *ctx) {
    char buffer[512];
    ssize_t bytes = read_file(token_file, buffer, sizeof(buffer));
    
    if (bytes < 0) {
        fprintf(stderr, "Failed to read token file: %s\n", token_file);
        return -1;
    }
    
    /* Copy and trim whitespace */
    safe_strncpy(ctx->token, buffer, sizeof(ctx->token));
    trim_whitespace(ctx->token);
    
    if (strlen(ctx->token) == 0) {
        fprintf(stderr, "Token file is empty: %s\n", token_file);
        return -1;
    }
    
    return 0;
}

int auth_validate_token(const auth_context_t *ctx, const char *provided_token) {
    if (!provided_token || !ctx->token[0]) {
        return 0;
    }
    
    return strcmp(ctx->token, provided_token) == 0;
}
