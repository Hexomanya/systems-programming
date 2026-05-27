#include <assert.h>
#include <errno.h>
#include <inttypes.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include "workers.h"
#include "factorize.h"
#include "queue.h"

enum { NUM_WORKERS = 4 };

static pthread_t workerThreads[NUM_WORKERS];
static size_t workersActive = 0U;

int sendNumbers(int clientSocket, uint8_t factorCount, uint64_t *res){
	size_t size = sizeof(factorCount);
	ssize_t tmp = send(clientSocket, &factorCount, size, MSG_NOSIGNAL);
	if(tmp == -1){
		printf("[Socket %d](sendNumbers)(factorCount): Could not send Message.",clientSocket);
		return tmp;
	}
	if (tmp != (ssize_t) size){
		printf("[Socket %d](sendNumbers)(factorCount): Did not send whole message: %zi from %zu",clientSocket,tmp,size);
		return -1;
	}
	size = factorCount* sizeof(*res);
	tmp = send(clientSocket, res, size, MSG_NOSIGNAL);
	if(tmp == -1){
		printf("[Socket %d](sendNumbers)(res): Could not send Message.",clientSocket);
		return tmp;
	}
	if (tmp != (ssize_t) size){
		printf("[Socket %d](sendNumbers)(res): Did not send whole message: %zi from %zu",clientSocket,tmp,size);
		return -1;
	}
	return 1;
}
static void *worker(void *dummy)
{
	for(;;)
	{
		//TODO: Fetch job from the queue
		int clientSocket;
		uint64_t number;
		queueRemove(&clientSocket, &number);
		//TODO: factorize() the number
		uint8_t factorCount;
		uint64_t *res = factorize(number, &factorCount);
		if(res == NULL){
			perror("Facorize failed!");
			return NULL;
		}
		//TODO: Send number of factors and the factors themselves to the client
		int tmp = sendNumbers(clientSocket, factorCount, res);
		if(tmp < 1){
			perror("Error when sending numbers to Client.");
		}
		//TODO: Release resources
		free(res);
		close(clientSocket);
		//TODO: Error handling!
	}

	return dummy;
}

size_t workersStart(void)
{
	assert(workersActive == 0U);

	for(size_t i=0U; i<NUM_WORKERS; ++i)
	{
		if((errno = pthread_create(&workerThreads[workersActive], NULL, worker, NULL)) != 0)
			perror("Cannot start a worker thread");
		else
			++workersActive;
	}

	return workersActive;
}
