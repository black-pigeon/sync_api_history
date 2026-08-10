#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/param.h>
#include <syslog.h>
#include <errno.h>
#include <sys/wait.h>
#include <sys/sem.h>
#include <sys/ipc.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/time.h>
#include <netinet/tcp.h>
#include <math.h>

#include "log.h"
// #include "net_main.hpp"

#define FIFO_FILE "./logfifo"

#if 0
#define  CLIENT_MAX              (5)
typedef struct client_group_struct {
	int socket[CLIENT_MAX];
	struct sockaddr_in addr[CLIENT_MAX];
}client_group_t;

static ringbuffer_t  g_obj_send_buff;
static unsigned char g_buffer_ptr[QUEUE_MAX_SIZE];
static mutex_lock_t g_send_log_lock;
#endif

typedef struct tcp_client_group_struct {
	int socket[5];
	struct sockaddr_in addr[5];
	pthread_mutex_t mutex;
}tcp_client_group_t;

static pthread_t g_send_log_tid;
static pthread_t g_sendsend_log_tid;
static tcp_client_group_t g_tcp_client_grp;

FILE *LogFp = NULL;
int LogEnable = 0;
long getFileSize(char *filename)
{
	long length = 0;
	FILE *fp = NULL;

	fp = fopen(filename, "rb");
	if(fp != NULL)
	{
		fseek(fp, 0, SEEK_END);
		length = ftell(fp);

		fclose(fp);
		fp = NULL;
	}

	return length;
}

void getLocalTime(char *buffer)
{
	time_t rawtime;
	struct tm *timeinfo;

	memset(buffer, 0, sizeof(buffer));
	time(&rawtime);
	timeinfo = localtime(&rawtime);
	sprintf(buffer, "%04d%02d%02d", timeinfo->tm_year+1900, timeinfo->tm_mon+1, timeinfo->tm_mday);
	return;
}

int DEBUG_Init(int log_Ena)
{
	long length; 

	if (access(LOG_FILENAME,  F_OK) !=-1)
	{
		length  = getFileSize(LOG_FILENAME);
		if(length > FILE_MAX_SIZE)
		{
			rename(LOG_FILENAME,  LOG_0_FILENAME);
			//unlink(LOG_FILENAME);
			remove(LOG_FILENAME);
			sync();
		}
	}

	LogEnable = log_Ena;
	LogFp = fopen(LOG_FILENAME, "w+");
	if(LogFp != NULL)
		return 0;
	else 
		return -1;
}

int DEBUG_Log(const char *format, ...)
{
	va_list arg;
	int done;
	
	if(LogFp !=NULL)
	{
		va_start(arg, format);
		if(! LogEnable)
		{
			vprintf(format, arg);
		}
		else
		{
			done = vfprintf(LogFp, format, arg);
		}
		va_end(arg);

		fflush(LogFp);
		return done;
	}
	else 
		return -1;

}

int DEBUG_Close(void)
{
	if(LogFp != NULL)
	{
		fflush(LogFp);
		fclose(LogFp);
		LogFp = NULL;
		return 0;
	}
	else 
		return -1;
}

/*---------------------------------------------------------------------------------*/
// ring buffer
/*---------------------------------------------------------------------------------*/
#if 1
void *sy_fifo_init(void *arg)
{
	int sockfd, ret=0, onnnn;
	struct sockaddr_in my_addr;
	unsigned short port = 8181;//port
	int err_log, i, flag;
	char tmpChar;
	
	/* create tcp socket */
	sockfd = socket(AF_INET, SOCK_STREAM, 0);   
	if(sockfd < 0) {
		perror("socket");
		exit(-1);
	}

	onnnn = 1;
	if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, (void *)&onnnn, sizeof(int)) == -1)
	{
		perror("setsockopt");
		close(sockfd);
		exit(-1);
	}
	
	/* setting */
	bzero(&my_addr, sizeof(my_addr));
	my_addr.sin_family = AF_INET;
	my_addr.sin_port   = htons(port);
	my_addr.sin_addr.s_addr = htonl(INADDR_ANY);
	
	/* bind */
	err_log = bind(sockfd, (struct sockaddr*)&my_addr, sizeof(my_addr));
	if( err_log != 0) {
		perror("binding");
		close(sockfd);		
		exit(-1);
	}
	
	/* listen */
	err_log = listen(sockfd, 10); 
	if(err_log != 0) {
		perror("listen");
		close(sockfd);
		exit(-1);
	}
	
	/* wait clients connection */
	while(1) {
		char cli_ip[INET_ADDRSTRLEN] = {0};
		struct sockaddr_in client_addr;
		socklen_t cliaddr_len = sizeof(client_addr);
		
		/* accept */
		int connfd = accept(sockfd, (struct sockaddr*)&client_addr, &cliaddr_len);
		if(connfd < 0) {
			perror("accept");
			close(sockfd);
			exit(-1);
		}

		/* print client port and ip */
		memset(cli_ip, 0, sizeof(cli_ip));
		inet_ntop(AF_INET, &client_addr.sin_addr, cli_ip, INET_ADDRSTRLEN);
		printf("----------LOGLOGLOGLOGLOGLOGLOG----------\n");
		printf("LOG client ip=%s,port=%d\n", cli_ip,ntohs(client_addr.sin_port));

		pthread_mutex_lock(&g_tcp_client_grp.mutex);
		flag = 0;
		for (i=0; i<5; i++) {
			if (g_tcp_client_grp.socket[i] < 0) {
				g_tcp_client_grp.socket[i] = connfd;
				memcpy(&g_tcp_client_grp.addr[i], &client_addr, sizeof(client_addr));
				flag = 1;
				break;
			}
		}
		if (!flag)
			close(connfd);
		pthread_mutex_unlock(&g_tcp_client_grp.mutex);
	}

	close(sockfd);

}

void *sy_fifo_log(void *arg)
{
	char sendBuf[512];
	struct tcp_info info;
	int log_fd, len, i, size, flag=0;
	int info_len = sizeof(info);

	//if ((log_fd = open(FIFO_FILE,O_RDONLY | O_NONBLOCK)) < 0)
	if ((log_fd = open(FIFO_FILE,O_RDONLY | O_NONBLOCK)) < 0)
	{ 
		perror("sy_fifo_log: open error");
		exit(-1); 
	}
	
	/* send log to client */
	while (1)
	{
		for (i=0; i<5; i++)
		{
			pthread_mutex_lock(&g_tcp_client_grp.mutex);
			getsockopt(g_tcp_client_grp.socket[i], IPPROTO_TCP, TCP_INFO, &info, (socklen_t*)&info_len);
			if (info.tcpi_state==TCP_ESTABLISHED)
			{
				//printf("donnt come here????\n");
				flag = 1;
			}
			else
			{
				if (g_tcp_client_grp.socket[i] >= 0)
					close(g_tcp_client_grp.socket[i]);
				g_tcp_client_grp.socket[i] = -1;
				//printf("i=%d come here????\n", i);
			}
			pthread_mutex_unlock(&g_tcp_client_grp.mutex);
		}
		
		if (flag)
		{
			memset(sendBuf, 0, sizeof(sendBuf));
			if ((len = read(log_fd, sendBuf, sizeof(sendBuf))) > 0)
			{
				//printf("read len:%d, %s\n", len, sendBuf);
				for (i=0; i<5; i++)
				{
					if (g_tcp_client_grp.socket[i] < 0)
						continue;
					size = send(g_tcp_client_grp.socket[i], sendBuf, len, MSG_NOSIGNAL);
					if (size < 0)
					{
						//printf("send failed, close the fd!\n");
						pthread_mutex_lock(&g_tcp_client_grp.mutex);
						if (g_tcp_client_grp.socket[i] >= 0)
							close(g_tcp_client_grp.socket[i]);
						g_tcp_client_grp.socket[i] = -1;
						pthread_mutex_unlock(&g_tcp_client_grp.mutex);
						//printf("handle close fd finished!\n");
					}
				}
			}
		}
		flag = 0;
		
		//printf("system log thread is alive!\n");
		usleep(10000);
	}

	close(log_fd);
}
#elif 0
void *sy_fifo_log(void *arg)
{
	int sockfd, ret=0, onnnn;
	struct sockaddr_in my_addr;
	unsigned short port = 8181;//port
	int err_log, i, flag=1;
	char tmpChar;
	char sendBuf[512];
	struct tcp_info info;
	int log_fd, len, size;
	int info_len = sizeof(info);

	printf("enter sy_fifo_log, %d\n", __LINE__);
	printf("enter sy_fifo_log, %d\n", __LINE__);
	printf("enter sy_fifo_log, %d\n", __LINE__);

	/* open fifo file */
	//if ((log_fd = open(FIFO_FILE,O_RDONLY | O_NONBLOCK)) < 0)
	if ((log_fd = open(FIFO_FILE,O_RDWR)) < 0)
	{ 
		printf("enter sy_fifo_log, %d\n", __LINE__);
		perror("sy_fifo_log: open error");
		exit(-1); 
	}

	printf("enter sy_fifo_log, %d\n", __LINE__);
	
	/* create tcp socket */
	sockfd = socket(AF_INET, SOCK_STREAM, 0);   
	if(sockfd < 0) {
		perror("socket");
		exit(-1);
	}

	printf("enter sy_fifo_log, %d\n", __LINE__);

	onnnn = 1;
	if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, (void *)&onnnn, sizeof(int)) == -1)
	{
		perror("setsockopt");
		close(sockfd);
		exit(-1);
	}

	printf("enter sy_fifo_log, %d\n", __LINE__);
	
	/* setting */
	bzero(&my_addr, sizeof(my_addr));
	my_addr.sin_family = AF_INET;
	my_addr.sin_port   = htons(port);
	my_addr.sin_addr.s_addr = htonl(INADDR_ANY);
	
	/* bind */
	err_log = bind(sockfd, (struct sockaddr*)&my_addr, sizeof(my_addr));
	if( err_log != 0) {
		perror("binding");
		close(sockfd);		
		exit(-1);
	}
	printf("enter sy_fifo_log, %d\n", __LINE__);
	
	/* listen */
	err_log = listen(sockfd, 10); 
	if(err_log != 0) {
		perror("listen");
		close(sockfd);
		exit(-1);
	}
	printf("enter sy_fifo_log, %d\n", __LINE__);

	printf("enter sy_fifo_log, %d\n", __LINE__);
	
	/* wait clients connection */
	while(1) {
		char cli_ip[INET_ADDRSTRLEN] = {0};
		struct sockaddr_in client_addr;
		socklen_t cliaddr_len = sizeof(client_addr);
		
		/* accept */
		printf("enter sy_fifo_log, %d\n", __LINE__);
		int connfd = accept(sockfd, (struct sockaddr*)&client_addr, &cliaddr_len);
		if(connfd < 0) {
			perror("accept");
			close(sockfd);
			exit(-1);
		}

		/* print client port and ip */
		memset(cli_ip, 0, sizeof(cli_ip));
		inet_ntop(AF_INET, &client_addr.sin_addr, cli_ip, INET_ADDRSTRLEN);
		printf("----------LOGLOGLOGLOGLOGLOGLOG----------\n");
		printf("LOG client ip=%s,port=%d\n", cli_ip,ntohs(client_addr.sin_port));

		flag = 1;
		while (flag) {
			memset(sendBuf, 0, sizeof(sendBuf));
			if ((len = read(log_fd, sendBuf, sizeof(sendBuf))) > 0)
			{
				//printf("read len:%d, %s\n", len, sendBuf);
				size = send(connfd, sendBuf, len, MSG_NOSIGNAL);
				if (size < 0)
				{
					printf("before close!\n");
					close(connfd);
					flag = 0;
					printf("after close!\n");
				}
			}
			else
			{
				getsockopt(connfd, IPPROTO_TCP, TCP_INFO, &info, (socklen_t*)&info_len);
				if (info.tcpi_state==TCP_ESTABLISHED)
				{
					flag = 1;
				}
				else
				{
					printf("client disconnected!\n");
					flag = 0;
					close(connfd);
				}
			}
		}
	}

	close(log_fd);
	close(sockfd);
}
#else
void *sy_fifo_init(void *arg)
{
	int sockfd, ret=0, log_fd;
	struct sockaddr_in my_addr;
	unsigned short port = 8181;//port
	int err_log, i, size, len;
	int sb = 1;
	char sendBuf[512], tmpChar;

	//if ((log_fd = open(FIFO_FILE,O_RDONLY | O_NONBLOCK)) < 0)
	if ((log_fd = open(FIFO_FILE,O_RDONLY | O_NONBLOCK)) < 0)
	{ 
		perror("open error");
		exit(-1); 
	}
	
	/* create udp socket */
	sockfd = socket(AF_INET, SOCK_DGRAM, 0);   
	if(sockfd < 0) {
		perror("socket");
		exit(-1);
	}

	/* set broadcast prop */
	err_log = setsockopt(sockfd, SOL_SOCKET, SO_BROADCAST, &sb, sizeof(int));
	if( err_log != 0) {
		perror("setsockopt");
		close(sockfd);		
		exit(-1);
	}
	
	/* setting */
	bzero(&my_addr, sizeof(my_addr));
	my_addr.sin_family = AF_INET;
	my_addr.sin_port   = htons(port);
	my_addr.sin_addr.s_addr = htonl(INADDR_BROADCAST);
	
	/* broadcast msg */
	while(1)
	{
		memset(sendBuf, 0, sizeof(sendBuf));
		if ((len = read(log_fd, sendBuf, sizeof(sendBuf))) > 0)
		{
			//printf("read len:%d, %s\n", len, sendBuf);
			size = sendto(sockfd, sendBuf, len, 0, (struct sockaddr*)&my_addr, sizeof(my_addr)) ;
			if (size < 0)
			{
			}
		}
		else
		{
			//printf("system log thread is alive!\n");
			usleep(50000);
		}
	}

	close(log_fd);
	close(sockfd);

}
#endif

void system_log_init(void)
{
	FILE* file = fopen(LOG_FILENAME, "w");
	fseek(file, 0, SEEK_SET);
	fclose(file);
	usleep(2000000);
}

void system_log_append(char *data)
{
	int len, i, fd;

	//mutex_lock(&g_send_log_lock);
	len = strlen(data);
	//for (i=0; i<len; i++)
	//	ringbuffer_write(data[i], &g_obj_send_buff);
	//printf("sy_obj_fifo_append: %s", g_obj_send_buff.buffer_ptr);
	//mutex_unlock(&g_send_log_lock);
    // if ((fd = open(FIFO_FILE, O_WRONLY | O_NONBLOCK)) < 0)
    // { 
    //     perror("system_log_append: open error");
	// 	return;
    // }

	// write(fd, data, len);
	FILE* file = fopen(LOG_FILENAME, "a");

    fwrite(data, sizeof(char), len, file);

	fclose(file);

	//if ((len = write(fd, data, len)) > 0)
	//{
	//	printf("Write %s to FIFO\n", data);
	//}
	
	// close(fd);
}

#if 0
void ringbuffer_init(ringbuffer_t *rb, unsigned char *pool, unsigned int size)
{
    /* initialize read and write index */
    rb->read_index = 0;
    rb->write_index = 0;

    /* set buffer pool and size */
    rb->buffer_ptr = pool;
    rb->buffer_size = size;
}

int ringbuffer_write(unsigned char ch, ringbuffer_t *rb)
{
    if (rb->read_index == ((rb->write_index + 1) % rb->buffer_size))
    {
        return -1;
    }
    else
    {
        rb->buffer_ptr[rb->write_index] = ch;
        rb->write_index = (rb->write_index + 1) % rb->buffer_size;
        return 0;
    }
}

int ringbuffer_read(unsigned char *ch, ringbuffer_t *rb)
{
    if (rb->read_index == rb->write_index)
    {
        return -1;
    }
    else
    {
        *ch = rb->buffer_ptr[rb->read_index];
        rb->read_index = (rb->read_index + 1) % rb->buffer_size;
        return 0;
    }
}
#endif

