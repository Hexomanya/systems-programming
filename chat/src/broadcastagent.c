#include <pthread.h>
#include <mqueue.h>
#include <stdlib.h>
#include <semaphore.h>
#include "broadcastagent.h"
#include "util.h"
#include "user.h"
#include "network.h"

static pthread_t threadId;
static int permissionMode = 0600;
static pthread_mutex_t agentLock = PTHREAD_MUTEX_INITIALIZER;
static sem_t semPause;

int pauseAgent(){
	sem_wait(&semPause);
	return 1;
}
int resumeAgent(){
	sem_post(&semPause);
	return 1;
}

static void *broadcastAgent(void *arg)
{
	Message buffer;
	//Implement thread function for the broadcast agent here!
	for(;;)
	{
		
		int dbug = mq_receive(messageQueue, (char *) &buffer, sizeof(Message), 0);
		if (dbug == -1){
			errnoPrint("(broadcastAgent): Error with mq_receive");
			broadcastAgentCleanup();
			return arg;
		}
		//Send Message to all
		
		sem_wait(&semPause);
		sem_post(&semPause);
		
		pthread_mutex_lock(&agentLock);
		broadcastMessage(&buffer);
		pthread_mutex_unlock(&agentLock);
	}
	//infoPrint("out");
	broadcastAgentCleanup();
	return arg;
}

int broadcastAgentInit(void)
{
	/*
	https://man7.org/linux/man-pages/man7/sem_overview.7.html
	https://users.pja.edu.pl/~jms/qnx/help/watcom/clibref/mq_overview.html#MqFlags 
	https://www.softprayog.in/programming/interprocess-communication-using-posix-message-queues-in-linux
	*/

	//Sem_open will persist
	int tmp = sem_init(&semPause, 0, 1);
	if(tmp == -1){
		errnoPrint("(broadcastAgentInit): Could not init Semaphore.");
		return -1;
	}	
	const char *queueName = QUEUENAME;
	struct mq_attr attr;
	attr.mq_flags = 0;
	attr.mq_maxmsg = 10;
	attr.mq_msgsize = sizeof(Message);
	
	//create message queue
	messageQueue = mq_open(queueName, O_RDWR | O_CREAT, permissionMode, &attr);
	if (messageQueue == -1){
		errorPrint("(broadcastAgentInit): Could not open Message Queue!");
		broadcastAgentCleanup();
		return -1;
	}
	mq_unlink(queueName);
	
	//start thread
	int dbug = pthread_create(&threadId, NULL, broadcastAgent, NULL);
	if (dbug != 0) {
		errorPrint("(broadcastAgentInit): Error when creating broadcastAgent");
		broadcastAgentCleanup();
		return -1;
	}else{return 1;}
	
	//never reached
	broadcastAgentCleanup();
	return -1; 
}

void broadcastAgentCleanup(void)
{
	//stop thread
	pthread_exit(NULL);
	//destroy message queue
	mq_close(messageQueue);
	//destroy semaphore
	sem_destroy(&semPause);
	return;
}
