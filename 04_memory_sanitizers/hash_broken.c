/*
 * hash_broken.c - Deliberately flawed Hash Table for Sanitizer Verification.
 *
 * Demonstrates:
 * 1. Heap buffer overflow (off-by-one allocation omitting null terminator)
 * 2. Uninitialized memory read (reading unzeroed bucket pointers)
 * 3. Memory leaks on rehashing / destruction
 *
 * Strict C99 compliance: -std=c99 -Wall -Wextra -Werror -pedantic
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Entry {
    char *key;
    int value;
    struct Entry *next;
} Entry;

typedef struct {
    Entry **buckets;
    size_t capacity;
    size_t size;
} HashTable;

/* Function prototypes */
static unsigned long hash_function(const char *str);
static HashTable *create_hash_table_uninitialized(size_t capacity);
static HashTable *create_hash_table_zeroed(size_t capacity);
static void trigger_heap_buffer_overflow(HashTable *ht, const char *key, int val);
static void trigger_uninitialized_read(HashTable *ht, const char *key);

static unsigned long hash_function(const char *str)
{
    unsigned long hash = 5381;
    int c;
    while ((c = (unsigned char)*str++) != 0) {
        hash = ((hash << 5) + hash) + (unsigned long)c; /* hash * 33 + c */
    }
    return hash;
}

static HashTable *create_hash_table_uninitialized(size_t capacity)
{
    HashTable *ht = (HashTable *)malloc(sizeof(HashTable));
    if (ht == NULL) {
        return NULL;
    }
    ht->capacity = capacity;
    ht->size = 0;

    /*
     * Bug: Using malloc without memset/calloc.
     * The bucket array contains indeterminate stack/heap garbage pointers!
     */
    ht->buckets = (Entry **)malloc(capacity * sizeof(Entry *));
    return ht;
}

static HashTable *create_hash_table_zeroed(size_t capacity)
{
    HashTable *ht = (HashTable *)malloc(sizeof(HashTable));
    if (ht == NULL) {
        return NULL;
    }
    ht->capacity = capacity;
    ht->size = 0;
    ht->buckets = (Entry **)calloc(capacity, sizeof(Entry *));
    return ht;
}

static void trigger_heap_buffer_overflow(HashTable *ht, const char *key, int val)
{
    printf("[Sanitizer Target] Triggering Heap Buffer Overflow...\n");
    size_t len = strlen(key);

    /*
     * Bug: Allocating strlen(key) instead of strlen(key) + 1.
     * Writing the terminating '\0' overflows the heap allocation boundary!
     */
    char *k = (char *)malloc(len); /* Missing +1 byte for '\0' */
    if (k == NULL) {
        return;
    }

    /* Bug: Out-of-bounds write of null terminator past allocated chunk */
    for (size_t i = 0; i < len; ++i) {
        k[i] = key[i];
    }
    k[len] = '\0'; /* Writes out-of-bounds into heap metadata / neighbor */

    Entry *e = (Entry *)malloc(sizeof(Entry));
    if (e == NULL) {
        free(k);
        return;
    }
    e->key = k;
    e->value = val;

    size_t index = (size_t)(hash_function(key) % ht->capacity);
    e->next = ht->buckets[index];
    ht->buckets[index] = e;
    ht->size++;
}

static void trigger_uninitialized_read(HashTable *ht, const char *key)
{
    printf("[Sanitizer Target] Triggering Uninitialized Memory Read...\n");
    size_t index = (size_t)(hash_function(key) % ht->capacity);

    /*
     * Bug: ht->buckets was never zeroed. Reading ht->buckets[index]
     * yields uninitialized garbage, and evaluating entry->key crashes.
     */
    Entry *curr = ht->buckets[index];
    while (curr != NULL) {
        printf("[Lookup] Checking key at %p...\n", (void *)curr);
        if (strcmp(curr->key, key) == 0) {
            printf("[Lookup] Found value: %d\n", curr->value);
            return;
        }
        curr = curr->next;
    }
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--uninit") == 0) {
        HashTable *ht = create_hash_table_uninitialized(16);
        if (ht == NULL) {
            return 1;
        }
        trigger_uninitialized_read(ht, "gate_key");
        free(ht->buckets);
        free(ht);
    } else {
        /* Default mode: trigger heap buffer overflow */
        HashTable *ht = create_hash_table_zeroed(16);
        if (ht == NULL) {
            return 1;
        }
        trigger_heap_buffer_overflow(ht, "overflow_target_key", 42);

        /* Cleanup (partial) */
        free(ht->buckets);
        free(ht);
    }

    return 0;
}
