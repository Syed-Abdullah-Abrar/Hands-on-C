/*
 * segfault.c - Demonstration of invalid / NULL pointer dereference for GDB triage.
 *
 * Concepts tested:
 * - Null pointer dereference triggering SIGSEGV.
 * - Inspecting backtrace (bt), frame arguments, and register state in GDB.
 *
 * Strict C99 compliance: -std=c99 -Wall -Wextra -Werror -pedantic
 */

#include <stdio.h>
#include <stdlib.h>

/* Function prototypes */
static int process_sensor_record(const int *record);
static int compute_telemetry_batch(int **records, size_t count);

static int process_sensor_record(const int *record)
{
    /*
     * Crash site: Attempting to dereference pointer without validating
     * against NULL triggers page fault (SIGSEGV) at address 0x0.
     */
    return *record * 2 + 1;
}

static int compute_telemetry_batch(int **records, size_t count)
{
    int total = 0;
    for (size_t i = 0; i < count; ++i) {
        printf("[Telemetry] Processing sensor record index %zu...\n", i);
        total += process_sensor_record(records[i]);
    }
    return total;
}

int main(void)
{
    int sensor_a = 42;
    int sensor_b = 84;
    int *batch[4];

    batch[0] = &sensor_a;
    batch[1] = &sensor_b;
    batch[2] = NULL; /* Deliberate NULL pointer simulating missing sensor */
    batch[3] = &sensor_a;

    printf("[Main] Starting telemetry batch processing...\n");
    int result = compute_telemetry_batch(batch, 4);
    printf("[Main] Batch computation complete: %d\n", result);

    return 0;
}
