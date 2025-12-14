#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include <sys/types.h>

/* Safe string copy */
void safe_strncpy(char *dest, const char *src, size_t dest_size);

/* Trim leading and trailing whitespace */
char* trim_whitespace(char *str);

/* Read entire file into buffer */
ssize_t read_file(const char *path, char *buffer, size_t buffer_size);

/* Get current timestamp */
long long get_timestamp_ms(void);

#endif /* UTILS_H */
