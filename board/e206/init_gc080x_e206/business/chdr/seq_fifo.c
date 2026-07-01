
#include "seq_fifo.h"

// 初始化 FIFO
void fifo_init(SEQ_FIFO *fifo) {
    fifo->head = 0;
    fifo->tail = 0;
    fifo->count = 0;
}

// 检查 FIFO 是否为空
bool fifo_is_empty(SEQ_FIFO*fifo) {
    return fifo->count == 0;
}

// 检查 FIFO 是否已满
bool fifo_is_full(SEQ_FIFO*fifo) {
    return fifo->count == SEQ_FIFO_SIZE;
}

// 入队（添加数据）
bool fifo_enqueue(SEQ_FIFO*fifo, uint16_t value) {
    if (fifo_is_full(fifo)) {
        printf("FIFO 已满，无法入队\n");
        return false;
    }
    fifo->data[fifo->tail] = value;           // 将数据存入队尾
    fifo->tail = (fifo->tail + 1) % SEQ_FIFO_SIZE; // 更新尾指针，循环回到开头
    fifo->count++;                            // 元素数量加 1
    return true;
}

// 出队（移除数据）
bool fifo_dequeue(SEQ_FIFO*fifo, uint16_t *value) {
    if (fifo_is_empty(fifo)) {
        printf("FIFO 为空，无法出队\n");
        return false;
    }
    *value = fifo->data[fifo->head];          // 从队头获取数据
    fifo->head = (fifo->head + 1) % SEQ_FIFO_SIZE; // 更新头指针，循环回到开头
    fifo->count--;                            // 元素数量减 1
    return true;
}

// 打印 FIFO 内容
void fifo_print(SEQ_FIFO*fifo) {
    printf("FIFO 内容: ");
    for (int i = 0, idx = fifo->head; i < fifo->count; i++) {
        printf("%d ", fifo->data[idx]);
        idx = (idx + 1) % SEQ_FIFO_SIZE;
    }
    printf("\n");
}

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
