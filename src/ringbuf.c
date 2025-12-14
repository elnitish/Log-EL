#include "ringbuf.h"
#include <stdlib.h>
#include <string.h>

ringbuf_t* ringbuf_create(size_t capacity, size_t sample_size) {
    ringbuf_t *rb = malloc(sizeof(ringbuf_t));
    if (!rb) return NULL;
    
    rb->samples = malloc(capacity * sizeof(void*));
    if (!rb->samples) {
        free(rb);
        return NULL;
    }
    
    /* Pre-allocate all sample slots */
    for (size_t i = 0; i < capacity; i++) {
        rb->samples[i] = malloc(sample_size);
        if (!rb->samples[i]) {
            /* Cleanup on failure */
            for (size_t j = 0; j < i; j++) {
                free(rb->samples[j]);
            }
            free(rb->samples);
            free(rb);
            return NULL;
        }
        memset(rb->samples[i], 0, sample_size);
    }
    
    rb->capacity = capacity;
    rb->count = 0;
    rb->head = 0;
    rb->sample_size = sample_size;
    pthread_mutex_init(&rb->lock, NULL);
    
    return rb;
}

int ringbuf_push(ringbuf_t *rb, const void *sample) {
    if (!rb || !sample) return -1;
    
    pthread_mutex_lock(&rb->lock);
    
    /* Copy sample data */
    memcpy(rb->samples[rb->head], sample, rb->sample_size);
    
    rb->head = (rb->head + 1) % rb->capacity;
    if (rb->count < rb->capacity) {
        rb->count++;
    }
    
    pthread_mutex_unlock(&rb->lock);
    return 0; // Added return 0 for success
}

void* ringbuf_get_latest(ringbuf_t *rb) {
    if (!rb || rb->count == 0) return NULL;
    
    pthread_mutex_lock(&rb->lock);
    
    /* Latest is at (head - 1 + capacity) % capacity */
    size_t latest_idx = (rb->head + rb->capacity - 1) % rb->capacity;
    void *sample = rb->samples[latest_idx];
    
    pthread_mutex_unlock(&rb->lock);
    
    return sample;
}

size_t ringbuf_get_all(ringbuf_t *rb, void **out_samples) {
    if (!rb || !out_samples) return 0;
    
    pthread_mutex_lock(&rb->lock);
    
    size_t count = rb->count;
    if (count == 0) {
        pthread_mutex_unlock(&rb->lock);
        return 0;
    }
    
    /* Calculate start index (oldest sample) */
    size_t start_idx;
    if (rb->count < rb->capacity) {
        start_idx = 0;
    } else {
        start_idx = rb->head;
    }
    
    /* Copy samples in chronological order */
    for (size_t i = 0; i < count; i++) {
        size_t idx = (start_idx + i) % rb->capacity;
        out_samples[i] = rb->samples[idx];
    }
    
    pthread_mutex_unlock(&rb->lock);
    
    return count;
}

void ringbuf_destroy(ringbuf_t *rb) {
    if (!rb) return;
    
    pthread_mutex_destroy(&rb->lock);
    
    if (rb->samples) {
        for (size_t i = 0; i < rb->capacity; i++) {
            free(rb->samples[i]);
        }
        free(rb->samples);
    }
    
    free(rb);
}
