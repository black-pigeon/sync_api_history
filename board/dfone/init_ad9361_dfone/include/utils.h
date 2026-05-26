#ifndef __UTILS_H__
#define __UTILS_H__

/* Set thread priority to realtime */
int UTILS_SetThreadRealtimePriority(void);

/* Set CPU affinity to single CPU */
int UTILS_SetThreadAffinity(int cpu_id);

#endif
