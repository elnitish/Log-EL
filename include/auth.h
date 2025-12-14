#ifndef AUTH_H
#define AUTH_H

#include <stddef.h>

typedef struct {
    char token[256];
} auth_context_t;

/* Load token from file, returns 0 on success, -1 on error */
int auth_load_token(const char *token_file, auth_context_t *ctx);

/* Validate token, returns 1 if valid, 0 if invalid */
int auth_validate_token(const auth_context_t *ctx, const char *provided_token);

#endif /* AUTH_H */
