#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "queue.h"

typedef struct Job
{
	uint64_t number;
	int sock;
	struct Job *prev;
	struct Job *next;
} Job;

static Job *front = NULL;
static Job *back = NULL;
static sem_t semJobs;
static pthread_mutex_t qLock = PTHREAD_MUTEX_INITIALIZER;
//TODO: Add further static variables, if needed

int queueInit(void)
{
	return sem_init(&semJobs, 0, 0u);
}

int queueAdd(int sock, uint64_t number)
{
	//TODO: Add proper synchronization
	sem_post(&semJobs);
	pthread_mutex_lock(&qLock);
	Job *newJob = malloc(sizeof(*newJob));
	if(newJob == NULL)
	{
		pthread_mutex_unlock(&qLock);
		return -1;
	}

	newJob->number = number;
	newJob->sock = sock;
	newJob->prev = NULL;
	newJob->next = front;

	if(front != NULL)
		front->prev = newJob;
	else
		back = newJob;
	front = newJob;
	
	pthread_mutex_unlock(&qLock);
	return 0;
}

void queueRemove(int *sock, uint64_t *number)
{
	//TODO: Add proper synchronization
	sem_wait(&semJobs);
	pthread_mutex_lock(&qLock);
	if(sock != NULL)
		*sock = back->sock;
	if(number != NULL)
		*number = back->number;
		
	
	
	Job *prev = back->prev;
	free(back);
	if(prev == NULL)
		front = NULL;
	else
		prev->next = NULL;
	back = prev;
	pthread_mutex_unlock(&qLock);
}
