#ifndef  IIO_LOG_H
#define  IIO_LOG_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>

#define  FILE_MAX_SIZE (1024*1024*10)
#define  LOG_FILENAME  "chip_debug_log.txt"
#define  LOG_0_FILENAME  "chip_debug_log_0.txt"

int DEBUG_Init(int log_Ena);
int DEBUG_Log(const char *format, ...);
int DEBUG_Close(void);

/*---------------------------------------------------------------------------------*/
// ring buffer
/*---------------------------------------------------------------------------------*/
#if 0
#define QUEUE_MAX_SIZE (20*1024)
typedef struct _ringbuffer_t
{
	volatile unsigned int read_index;
	volatile unsigned int write_index;
	unsigned int buffer_size;
    unsigned char *buffer_ptr;
} ringbuffer_t;
void ringbuffer_init(ringbuffer_t *rb, unsigned char *pool, unsigned int size);
int ringbuffer_write(unsigned char ch, ringbuffer_t *rb);
int ringbuffer_read(unsigned char *ch, ringbuffer_t *rb);
#endif

void system_log_init(void);
void system_log_append(char *data);



#endif // IIO_LOG_H
