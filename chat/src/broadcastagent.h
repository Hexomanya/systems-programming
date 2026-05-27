#ifndef BROADCASTAGENT_H
#define BROADCASTAGENT_H
#include <mqueue.h>

#define QUEUENAME "/queueToRule"

int broadcastAgentInit(void);
void broadcastAgentCleanup(void);
int pauseAgent();
int resumeAgent();
mqd_t messageQueue;


#endif
