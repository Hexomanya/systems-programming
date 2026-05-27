#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include "queue.h"
#include "workers.h"

static int createPassiveSocket(uint16_t port)
{
	const int backlog = 4;

	const int fd = socket(AF_INET, SOCK_STREAM, 0);
	if(fd == -1)
		return -1;

	const int on = 1;
	setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));

	struct sockaddr_in address;
	memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_port = htons(port);
	address.sin_addr.s_addr = INADDR_ANY;
	if(bind(fd, (struct sockaddr *)&address, sizeof(address)) == -1)
		goto err;

	if(listen(fd, backlog) == -1)
		goto err;

	return fd;

err:
	close(fd);
	return -1;
}

static void acceptJobs(int passiveSocket)
{
	for(;;)
	{
		//TODO: Wait for client to connect
		int clientSocket = accept(passiveSocket, NULL, NULL);
		if (clientSocket < 0)
		{
			perror("(acceptJobs): Couldn't accept connection!");
			return;
		}
		
		//TODO: Receive the number to factorize from the client
		ssize_t tmp;
		uint64_t number;
		size_t size = sizeof(number);
	
		//Get Type
		tmp = recv(clientSocket, &number, size, MSG_WAITALL);
		if(tmp < 0){
			perror("(acceptJobs): Could not receive number!");	
		}
		printf("Received number is %ld \n", number);
		//TODO: Add job to the queue
		tmp = (ssize_t) queueAdd(clientSocket, number);
		//TODO: Do not forget to handle possible errors!
		if(tmp != 0){
			perror("(acceptJobs): error when adding jobs to queue!");
		}
		
	}
}

int main(void)
{
	const uint16_t port = (uint16_t)44444;

	if(queueInit() == -1)
	{
		perror("Cannot initialize job queue");
		return EXIT_FAILURE;
	}

	const int passiveSock = createPassiveSocket(port);
	if(passiveSock == -1)
	{
		perror("Cannot create server socket");
		return EXIT_FAILURE;
	}

	if(workersStart() == 0U)
	{
		fputs("Cannot start any worker threads, aborting!\n", stderr);
		close(passiveSock);
		return EXIT_FAILURE;
	}

	puts("Server ready.");
	acceptJobs(passiveSock);
}
