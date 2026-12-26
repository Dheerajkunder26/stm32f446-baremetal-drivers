#ifndef RING_BUFFFER_H
#define RING_BUFFFER_H
#include <stdint.h>

#define RB_SIZE 128u          /* power of 2 makes the wrap cheap, but % works too */

typedef struct {
    uint8_t  buf[RB_SIZE];
    uint32_t head;            /* next write position */
    uint32_t tail;            /* next read position */
    uint32_t count;           /* bytes currently stored */
    uint32_t overrun;         /* push attempted while full */
} ringbuf;

void rb_init(ringbuf *rb);
int  rb_push(ringbuf *rb, uint8_t b);   /* 1 = stored, 0 = full (counts overrun) */
int  rb_pop(ringbuf *rb, uint8_t *out); /* 1 = got a byte, 0 = empty */
uint32_t rb_count(const ringbuf *rb);
uint32_t rb_free(const ringbuf *rb);

#endif