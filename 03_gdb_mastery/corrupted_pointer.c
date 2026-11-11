/*
 * corrupted_pointer.c - Demonstration of dangling pointer / use-after-free.
 *
 * Concepts tested:
 * - Allocating heap structures, releasing memory via free(), and retaining stale pointers.
 * - Setting GDB hardware watchpoints (`watch`), memory dumps (`x/4xw`), and tracking mutations.
 *
 * Strict C99 compliance: -std=c99 -Wall -Wextra -Werror -pedantic
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct SessionRecord {
    int session_id;
    int access_count;
    char user_tag[16];
} SessionRecord;

/* Function prototypes */
static SessionRecord *create_session(int id, const char *tag);
static void destroy_session(SessionRecord *s);
static void log_session(const SessionRecord *s);

static SessionRecord *create_session(int id, const char *tag)
{
    SessionRecord *s = (SessionRecord *)malloc(sizeof(SessionRecord));
    if (s == NULL) {
        return NULL;
    }
    s->session_id = id;
    s->access_count = 1;
    strncpy(s->user_tag, tag, sizeof(s->user_tag) - 1);
    s->user_tag[sizeof(s->user_tag) - 1] = '\0';
    return s;
}

static void destroy_session(SessionRecord *s)
{
    printf("[System] Destroying session %d at %p...\n", s->session_id, (void *)s);
    free(s);
    /* Bug: Caller's pointer is not set to NULL, leaving a dangling reference */
}

static void log_session(const SessionRecord *s)
{
    printf("[Audit] Session ID: %d, Access Count: %d, User: %s\n",
           s->session_id, s->access_count, s->user_tag);
}

int main(void)
{
    printf("[Main] Initializing session...\n");
    SessionRecord *session = create_session(1001, "admin_user");
    if (session == NULL) {
        return 1;
    }

    log_session(session);

    printf("[Main] Destroying session...\n");
    destroy_session(session);

    /*
     * Bug: Use-After-Free.
     * The pointer `session` is stale. Re-allocating memory may overwrite
     * this chunk or the memory allocator may have poisoned it.
     */
    printf("[Main] Attempting to access stale session pointer...\n");
    session->access_count += 5; /* Writing to freed heap block */
    log_session(session);       /* Reading from freed heap block */

    return 0;
}
