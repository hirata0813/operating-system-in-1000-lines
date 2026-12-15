#include "kernel.h"
#include "common.h"

RingBuffer uart_buffer;

void rb_init(RingBuffer *rb) {
    *rb = (RingBuffer){0};
}

bool rb_is_empty(const RingBuffer *rb) {
    return rb->head == rb->tail;
}

bool rb_is_full(const RingBuffer *rb) {
    // 1要素空けて満杯かどうかを判定
    // このようにした方が，count を持たなくて済みシンプルになるから
    return (rb->head + 1) % RING_BUF_SIZE == rb->tail;
}

size_t rb_size(const RingBuffer *rb) {
    return (rb->head + RING_BUF_SIZE - rb->tail) % RING_BUF_SIZE;
}

void rb_push(RingBuffer *rb, uint8_t data) {
    bool was_full = rb_is_full(rb);
    rb->buf[rb->head] = data;
    printf("push: rb[%d]=%d\n", rb->head, rb->buf[rb->head]);
    rb->head = (rb->head + 1) % RING_BUF_SIZE;
    // 満杯の状態で追加した場合，tail も1つ進めて，最古のデータを捨てる
    // このようにしないと，最新のデータが最初に pop される
    if (was_full) {
        rb->tail = (rb->tail + 1) % RING_BUF_SIZE;
    }
    printf("rb_head: %d\n", rb->head);
    printf("rb_tail: %d\n", rb->tail);
    printf("rb_size: %d\n", rb_size(rb));
}

bool rb_pop(RingBuffer *rb, uint8_t *out_data) {
    if (rb_is_empty(rb) || out_data == NULL) {
        return false; /* 空の場合は読み出し失敗 */
    }
    *out_data = rb->buf[rb->tail];
    printf("pop: rb[%d]=%d\n", rb->tail, rb->buf[rb->tail]);
    rb->tail = (rb->tail + 1) % RING_BUF_SIZE;
    printf("rb_head: %d\n", rb->head);
    printf("rb_tail: %d\n", rb->tail);
    printf("rb_size: %d\n", rb_size(rb));
    return true;
}

