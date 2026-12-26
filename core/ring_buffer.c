#include <stdint.h>
#include <stdbool.h>
#include "ring_buffer.h"



void rb_init(ringbuf *rb)
{
    ringbuf * buffer = rb;
    buffer->head = 0;
    buffer->tail = 0;
}


int  rb_push(ringbuf *rb, uint8_t b)
{

    ringbuf * buffer = rb;
    if((buffer->head +1)% RB_SIZE == buffer->tail)
    {
        buffer->overrun ++;
        return 0;
    }
    buffer->buf[buffer->head &(RB_SIZE-1)] = b;
    buffer->head++;
    buffer->count ++;
    return 1;

}

int  rb_pop(ringbuf *rb, uint8_t *out)
{

    ringbuf * buffer = rb;
    if(buffer->head == buffer->tail)
    {
        return 0;
    }

    *out = buffer->buf[buffer->tail &(RB_SIZE-1)];
    buffer->tail++;
    buffer->count --;
    return 1;

}

uint32_t rb_count(const ringbuf *rb)
{

    // ringbuf * buffer = rb;
    
    // return buffer->count;

}



