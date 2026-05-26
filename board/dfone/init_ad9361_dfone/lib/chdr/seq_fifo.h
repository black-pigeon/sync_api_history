#ifndef _SEQ_FIFO_H
#define _SEQ_FIFO_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#define SEQ_FIFO_SIZE 32 // FIFO 的大小

typedef struct SEQ_FIFO{
    uint16_t data[SEQ_FIFO_SIZE]; // 队列数组
    int head;            // 队列头
    int tail;            // 队列尾
    int count;           // 队列中的元素数量
} SEQ_FIFO;

// 初始化 FIFO
void fifo_init(SEQ_FIFO *fifo);

// 检查 FIFO 是否为空
bool fifo_is_empty(SEQ_FIFO*fifo);

// 检查 FIFO 是否已满
bool fifo_is_full(SEQ_FIFO*fifo);

// 入队（添加数据）
bool fifo_enqueue(SEQ_FIFO*fifo, uint16_t value);

// 出队（移除数据）
bool fifo_dequeue(SEQ_FIFO*fifo, uint16_t *value);

// 打印 FIFO 内容
void fifo_print(SEQ_FIFO*fifo);
// // 测试 FIFO
// int main() {
//     SEQ_FIFO fifo;
//     fifo_init(&fifo);

//     // 测试入队
//     for (int i = 0; i < 10; i++) {
//         printf("入队: %d\n", i);
//         fifo_enqueue(&fifo, i);
//         fifo_print(&fifo);
//     }

//     // 测试出队
//     int value;
//     for (int i = 0; i < 5; i++) {
//         if (fifo_dequeue(&fifo, &value)) {
//             printf("出队: %d\n", value);
//             fifo_print(&fifo);
//         }
//     }

//     return 0;
// }

#endif