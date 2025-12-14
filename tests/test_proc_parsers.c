#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "../include/collector.h"

/* Test /proc/stat parsing */
void test_cpu_stats(void) {
    system_sample_t sample;
    
    int result = collector_system_collect(&sample);
    assert(result == 0);
    
    /* Verify we got some CPU data */
    assert(sample.num_cores > 0);
    assert(sample.cpu_total.user > 0 || sample.cpu_total.idle > 0);
    
    /* Verify per-core data */
    assert(sample.cpu_cores != NULL);
    
    printf("✓ CPU stats test passed (cores: %d)\n", sample.num_cores);
    
    collector_system_free(&sample);
}

/* Test /proc/meminfo parsing */
void test_memory_stats(void) {
    system_sample_t sample;
    
    int result = collector_system_collect(&sample);
    assert(result == 0);
    
    /* Verify memory data */
    assert(sample.mem_total > 0);
    assert(sample.mem_free >= 0);
    assert(sample.mem_available >= 0);
    
    printf("✓ Memory stats test passed (total: %llu KB)\n", 
           (unsigned long long)sample.mem_total);
    
    collector_system_free(&sample);
}

/* Test /proc/loadavg parsing */
void test_loadavg(void) {
    system_sample_t sample;
    
    int result = collector_system_collect(&sample);
    assert(result == 0);
    
    /* Verify load averages are reasonable */
    assert(sample.loadavg_1 >= 0.0);
    assert(sample.loadavg_5 >= 0.0);
    assert(sample.loadavg_15 >= 0.0);
    
    printf("✓ Load average test passed (1min: %.2f)\n", sample.loadavg_1);
    
    collector_system_free(&sample);
}

/* Test /proc/uptime parsing */
void test_uptime(void) {
    system_sample_t sample;
    
    int result = collector_system_collect(&sample);
    assert(result == 0);
    
    /* Verify uptime is positive */
    assert(sample.uptime_seconds > 0.0);
    
    printf("✓ Uptime test passed (%.0f seconds)\n", sample.uptime_seconds);
    
    collector_system_free(&sample);
}

/* Test process counting */
void test_process_count(void) {
    system_sample_t sample;
    
    int result = collector_system_collect(&sample);
    assert(result == 0);
    
    /* Verify we have at least a few processes */
    assert(sample.num_processes > 0);
    
    printf("✓ Process count test passed (%d processes)\n", sample.num_processes);
    
    collector_system_free(&sample);
}

/* Test system info */
void test_system_info(void) {
    system_sample_t sample;
    
    int result = collector_system_collect(&sample);
    assert(result == 0);
    
    /* Verify hostname and kernel version are set */
    assert(strlen(sample.hostname) > 0);
    assert(strlen(sample.kernel_version) > 0);
    
    printf("✓ System info test passed (hostname: %s, kernel: %s)\n",
           sample.hostname, sample.kernel_version);
    
    collector_system_free(&sample);
}

int main(void) {
    printf("Running /proc parser tests...\n\n");
    
    test_cpu_stats();
    test_memory_stats();
    test_loadavg();
    test_uptime();
    test_process_count();
    test_system_info();
    
    printf("\n✅ All /proc parser tests passed!\n");
    return 0;
}
