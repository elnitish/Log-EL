#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <pthread.h>
#include <stddef.h>
#include <time.h>

/* Generic ring buffer for storing samples */
typedef struct {
    void **samples;          /* Array of sample pointers */
    size_t capacity;         /* Maximum number of samples */
    size_t count;            /* Current number of samples */
    size_t head;             /* Write position */
    size_t sample_size;      /* Size of each sample */
    pthread_mutex_t lock;    /* Thread safety */
} ringbuf_t;

/* Create a new ring buffer with given capacity */
ringbuf_t* ringbuf_create(size_t capacity, size_t sample_size);

/* Add a sample to the ring buffer (copies data) */
int ringbuf_push(ringbuf_t *rb, const void *sample);

/* Get the latest sample (returns NULL if empty) */
void* ringbuf_get_latest(ringbuf_t *rb);

/* Get all samples in chronological order (oldest to newest) */
/* Caller must provide array of sufficient size (capacity) */
/* Returns number of samples copied */
size_t ringbuf_get_all(ringbuf_t *rb, void **out_samples);

/* Destroy ring buffer and free memory */
void ringbuf_destroy(ringbuf_t *rb);

#endif /* RING_BUFFER_H */
