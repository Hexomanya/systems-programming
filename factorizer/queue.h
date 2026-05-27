#ifndef QUEUE_H
#define QUEUE_H

#include <stdint.h>

int queueInit(void);
int queueAdd(int sock, uint64_t number);
void queueRemove(int *sock, uint64_t *number);

#endif
