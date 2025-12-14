#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <pthread.h>
#include "../include/ring_buffer.h"

typedef struct {
    int value;
    int sequence;
} test_sample_t;

/* Test basic push and get */
void test_basic_operations(void) {
    ring_buffer_t *rb = ring_buffer_create(5, sizeof(test_sample_t));
    assert(rb != NULL);
    
    /* Push some samples */
    for (int i = 0; i < 3; i++) {
        test_sample_t sample = {.value = i * 10, .sequence = i};
        ring_buffer_push(rb, &sample);
    }
    
    /* Get latest */
    test_sample_t *latest = (test_sample_t*)ring_buffer_get_latest(rb);
    assert(latest != NULL);
    assert(latest->sequence == 2);
    assert(latest->value == 20);
    
    printf("✓ Basic operations test passed\n");
    
    ring_buffer_destroy(rb);
}

/* Test wraparound */
void test_wraparound(void) {
    ring_buffer_t *rb = ring_buffer_create(3, sizeof(test_sample_t));
    assert(rb != NULL);
    
    /* Push more samples than capacity */
    for (int i = 0; i < 5; i++) {
        test_sample_t sample = {.value = i * 10, .sequence = i};
        ring_buffer_push(rb, &sample);
    }
    
    /* Should only have last 3 samples */
    void *samples[10];
    size_t count = ring_buffer_get_all(rb, samples);
    assert(count == 3);
    
    /* Verify they're in chronological order (oldest to newest) */
    test_sample_t *s0 = (test_sample_t*)samples[0];
    test_sample_t *s1 = (test_sample_t*)samples[1];
    test_sample_t *s2 = (test_sample_t*)samples[2];
    
    assert(s0->sequence == 2);
    assert(s1->sequence == 3);
    assert(s2->sequence == 4);
    
    printf("✓ Wraparound test passed\n");
    
    ring_buffer_destroy(rb);
}

/* Test get all samples */
void test_get_all(void) {
    ring_buffer_t *rb = ring_buffer_create(5, sizeof(test_sample_t));
    assert(rb != NULL);
    
    /* Push 3 samples */
    for (int i = 0; i < 3; i++) {
        test_sample_t sample = {.value = i * 10, .sequence = i};
        ring_buffer_push(rb, &sample);
    }
    
    /* Get all */
    void *samples[10];
    size_t count = ring_buffer_get_all(rb, samples);
    assert(count == 3);
    
    /* Verify order */
    for (size_t i = 0; i < count; i++) {
        test_sample_t *s = (test_sample_t*)samples[i];
        assert(s->sequence == (int)i);
    }
    
    printf("✓ Get all samples test passed\n");
    
    ring_buffer_destroy(rb);
}

/* Thread function for concurrent test */
void* push_thread(void *arg) {
    ring_buffer_t *rb = (ring_buffer_t*)arg;
    
    for (int i = 0; i < 100; i++) {
        test_sample_t sample = {.value = i, .sequence = i};
        ring_buffer_push(rb, &sample);
    }
    
    return NULL;
}

/* Test thread safety */
void test_thread_safety(void) {
    ring_buffer_t *rb = ring_buffer_create(10, sizeof(test_sample_t));
    assert(rb != NULL);
    
    pthread_t threads[4];
    
    /* Create multiple threads pushing concurrently */
    for (int i = 0; i < 4; i++) {
        pthread_create(&threads[i], NULL, push_thread, rb);
    }
    
    /* Wait for all threads */
    for (int i = 0; i < 4; i++) {
        pthread_join(threads[i], NULL);
    }
    
    /* Verify we have samples */
    test_sample_t *latest = (test_sample_t*)ring_buffer_get_latest(rb);
    assert(latest != NULL);
    
    printf("✓ Thread safety test passed\n");
    
    ring_buffer_destroy(rb);
}

int main(void) {
    printf("Running ring buffer tests...\n\n");
    
    test_basic_operations();
    test_wraparound();
    test_get_all();
    test_thread_safety();
    
    printf("\n✅ All ring buffer tests passed!\n");
    return 0;
}
