/*
 * list_broken.c - Deliberately flawed Doubly-Linked List for Sanitizer Verification.
 *
 * Demonstrates:
 * 1. Heap use-after-free (reading/writing to node after free)
 * 2. Heap double-free (re-freeing an already deallocated node)
 * 3. Memory leaks (abandoning node pointers without calling free)
 *
 * Strict C99 compliance: -std=c99 -Wall -Wextra -Werror -pedantic
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Node {
    int value;
    struct Node *prev;
    struct Node *next;
} Node;

typedef struct {
    Node *head;
    Node *tail;
    size_t size;
} DoublyLinkedList;

/* Function prototypes */
static DoublyLinkedList *list_create(void);
static void list_push_back(DoublyLinkedList *list, int val);
static void free_node_wrapper(void *ptr);
static void trigger_use_after_free(DoublyLinkedList *list);
static void trigger_double_free(DoublyLinkedList *list);
static void trigger_memory_leak(DoublyLinkedList *list);

static void free_node_wrapper(void *ptr)
{
    free(ptr);
}

static DoublyLinkedList *list_create(void)
{
    DoublyLinkedList *list = (DoublyLinkedList *)malloc(sizeof(DoublyLinkedList));
    if (list == NULL) {
        return NULL;
    }
    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
    return list;
}

static void list_push_back(DoublyLinkedList *list, int val)
{
    Node *node = (Node *)malloc(sizeof(Node));
    if (node == NULL) {
        return;
    }
    node->value = val;
    node->next = NULL;
    node->prev = list->tail;

    if (list->tail != NULL) {
        list->tail->next = node;
    } else {
        list->head = node;
    }
    list->tail = node;
    list->size++;
}

static void trigger_use_after_free(DoublyLinkedList *list)
{
    printf("[Sanitizer Target] Triggering Heap Use-After-Free...\n");
    if (list->head == NULL) {
        return;
    }

    Node *target = list->head;

    /* Flawed deletion logic: free first, then read target->next */
    free_node_wrapper(target);

    /* Bug: Dereferencing target->next after target has been freed */
    Node *dangling_next = target->next;
    if (dangling_next != NULL) {
        dangling_next->prev = NULL;
    }
    list->head = dangling_next;
}

static void trigger_double_free(DoublyLinkedList *list)
{
    printf("[Sanitizer Target] Triggering Heap Double-Free...\n");
    if (list->head == NULL) {
        return;
    }

    Node *target = list->head;
    list->head = target->next;

    /* First free */
    free_node_wrapper(target);

    /* Bug: Re-freeing the same pointer */
    free_node_wrapper(target);
}

static void trigger_memory_leak(DoublyLinkedList *list)
{
    printf("[Sanitizer Target] Triggering Direct Memory Leak...\n");
    /*
     * Bug: Resetting head and tail to NULL without iterating
     * and freeing the individual Node allocations.
     */
    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
    free(list); /* Leaks all active nodes! */
}

int main(int argc, char **argv)
{
    DoublyLinkedList *list = list_create();
    if (list == NULL) {
        return 1;
    }

    list_push_back(list, 10);
    list_push_back(list, 20);
    list_push_back(list, 30);

    if (argc > 1 && strcmp(argv[1], "--double-free") == 0) {
        trigger_double_free(list);
    } else if (argc > 1 && strcmp(argv[1], "--leak") == 0) {
        trigger_memory_leak(list);
    } else {
        /* Default mode: trigger use-after-free */
        trigger_use_after_free(list);
    }

    return 0;
}
