/* Use non portable functions */
#define _GNU_SOURCE

/* Public header file */
#include "utils.h"

/* Standard libraries */
#include <errno.h>
#include <pthread.h>
#include <stdio.h>

int UTILS_SetThreadRealtimePriority(void)
{
    int rc;

	int max_prio = sched_get_priority_max(SCHED_RR);
	if (max_prio >= 0) {
		struct sched_param sch;
		sch.sched_priority = max_prio;
		rc = pthread_setschedparam(pthread_self(), SCHED_RR, &sch);
		if (rc) {
			errno = rc;
			perror("Failed to set priority");
		}
	} else {
		perror("Failed to query thread schedular priorities");
	}

    return rc;
}

int UTILS_SetThreadAffinity(int cpu_id)
{
    int rc;

    /* Clear the cpuset */
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);

    /* Set the CPU affinity for the thread */
    CPU_SET(cpu_id, &cpuset);

    printf("thread id :%ld \r\n", pthread_self());

    /* Set affinity */
    rc = pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);
    if (rc) {
        errno = rc;
        perror("Failed to set affinity");
    }

    return rc;
}
