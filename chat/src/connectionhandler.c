#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

#include "connectionhandler.h"
#include "clientthread.h"
#include "util.h"
#include "user.h"

static int createPassiveSocket(in_port_t port)
{
	/* Socket creation */
	int newSocket = socket(AF_INET,SOCK_STREAM,0);
	int on = 1;
	setsockopt(newSocket, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on)); 
	if(newSocket < 0)
	{
		errorPrint("(createPassiveSocket): Couldn't create Socket!");
		return -1;
	}
	/*Setup*/
	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port); /* htons = convertion */
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	
	/*Bind Socket*/
	int newBind = bind(newSocket, (struct sockaddr *)&addr, sizeof(addr));
	if (newBind < 0){
		errorPrint("(createPassiveSocket): Couldn't bind socket to address");
		return -1;
	}
	
	/*Wait for connection */
	int listener = listen(newSocket, 5); /*backlog normaly number between 4-10*/
	if(listener == -1){
		errorPrint("(createPassiveSocket): Something went wrong when creating the listener!");
		return -1;
	}
	errno = ENOSYS;
	return newSocket;
}

int connectionHandler(in_port_t port)
{
	int newSocket = createPassiveSocket(port);
	if(newSocket == -1)
	{
		errnoPrint("(connectionHandler): Unable to create passive socket");
		return -1;
	}

	for(;;)
	{
		/*Accept connection*/
		int clientSocket = accept(newSocket, NULL, NULL);
		if (clientSocket < 0)
		{
			errorPrint("(connectionHandler): Couldn't accept connection!");
			return -1;
		}

		/*Create Thread and addtolist*/	
		pthread_t clientT;
		int dbug = pthread_create(&clientT, NULL, clientthread,(void *)(intptr_t) clientSocket);
		if (dbug != 0) {
			errorPrint("(connectionHandler): Error when creating clienThread");
			return -1;
		}		
	}
	
	//never reached
	return 0;	
}
