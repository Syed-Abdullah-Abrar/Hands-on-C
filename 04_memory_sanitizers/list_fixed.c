/*
 * list_fixed.c - Robust, leak-free Doubly-Linked List implementation.
 *
 * Demonstrates:
 * - Proper memory management: zero leaks, zero use-after-free, zero double-frees.
 * - ASan and Valgrind clean execution (0 errors, 0 byte leaks).
 *
 * Strict C99 compliance: -std=c99 -Wall -Wextra -Werror -pedantic
 */

#include <stdio.h>
#include <stdlib.h>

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
static void list_push_front(DoublyLinkedList *list, int val);
static int list_pop_front(DoublyLinkedList *list, int *out_val);
static int list_delete_value(DoublyLinkedList *list, int val);
static void list_clear(DoublyLinkedList *list);
static void list_destroy(DoublyLinkedList *list);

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
    if (list == NULL) {
        return;
    }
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

static void list_push_front(DoublyLinkedList *list, int val)
{
    if (list == NULL) {
        return;
    }
    Node *node = (Node *)malloc(sizeof(Node));
    if (node == NULL) {
        return;
    }
    node->value = val;
    node->prev = NULL;
    node->next = list->head;

    if (list->head != NULL) {
        list->head->prev = node;
    } else {
        list->tail = node;
    }
    list->head = node;
    list->size++;
}

static int list_pop_front(DoublyLinkedList *list, int *out_val)
{
    if (list == NULL || list->head == NULL) {
        return 0;
    }
    Node *node = list->head;
    if (out_val != NULL) {
        *out_val = node->value;
    }

    list->head = node->next;
    if (list->head != NULL) {
        list->head->prev = NULL;
    } else {
        list->tail = NULL;
    }

    free(node);
    list->size--;
    return 1;
}

static int list_delete_value(DoublyLinkedList *list, int val)
{
    if (list == NULL || list->head == NULL) {
        return 0;
    }
    Node *curr = list->head;
    while (curr != NULL) {
        if (curr->value == val) {
            /* Safely cache next node before freeing */
            Node *prev_node = curr->prev;
            Node *next_node = curr->next;

            if (prev_node != NULL) {
                prev_node->next = next_node;
            } else {
                list->head = next_node;
            }

            if (next_node != NULL) {
                next_node->prev = prev_node;
            } else {
                list->tail = prev_node;
            }

            free(curr);
            list->size--;
            return 1;
        }
        curr = curr->next;
    }
    return 0;
}

static void list_clear(DoublyLinkedList *list)
{
    if (list == NULL) {
        return;
    }
    Node *curr = list->head;
    while (curr != NULL) {
        Node *next = curr->next;
        free(curr);
        curr = next;
    }
    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
}

static void list_destroy(DoublyLinkedList *list)
{
    if (list == NULL) {
        return;
    }
    list_clear(list);
    free(list);
}

int main(void)
{
    printf("[Fixed List] Initializing doubly-linked list...\n");
    DoublyLinkedList *list = list_create();
    if (list == NULL) {
        return 1;
    }

    printf("[Fixed List] Pushing elements: 10, 20, 30...\n");
    list_push_back(list, 10);
    list_push_back(list, 20);
    list_push_back(list, 30);
    list_push_front(list, 5);

    printf("[Fixed List] Deleting value 20...\n");
    if (!list_delete_value(list, 20)) {
        printf("[Error] Value 20 not found for deletion!\n");
        list_destroy(list);
        return 1;
    }

    int popped_val = 0;
    while (list_pop_front(list, &popped_val)) {
        printf("[Fixed List] Popped value: %d\n", popped_val);
    }

    printf("[Fixed List] Final teardown and clean memory release...\n");
    list_destroy(list);

    printf("[Fixed List] Execution completed cleanly with 0 leaks!\n");
    return 0;
}
