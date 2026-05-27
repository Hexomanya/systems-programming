#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <mqueue.h>
#include <semaphore.h>
#include <errno.h>
#include "clientthread.h"
#include "user.h"
#include "util.h"
#include "broadcastagent.h"
#include "network.h"


bool paused = false;
//Final commit checker
void closeThread(int socket, pthread_t thread){
	int tmp = close(socket);
	if(tmp == 0){
		infoPrint("[Socket %d](closeThread): Socket closed", socket);
	}else{
		errnoPrint("[Socket %d](closeThread): Socket couldn't be closed", socket);
	}

	tmp = pthread_cancel(thread);
	if(tmp != 0){
		errnoPrint("[Socket %d](closeThread): Couldn't close Thread",socket);
	}else{infoPrint("[Socket %d](closeThread): Thread closed.", socket);}
	//errno = pthread_join(thread, NULL);
}


void removeClient(User *self, uint8_t code)
{
	//Copy name so its not null
	char safeName[sizeof(self->name)];
	strncpy (safeName, self->name,sizeof(safeName));
	int safeSocket = self->socket;
	pthread_t safeThread = self->thread;
	
	infoPrint("[Socket %d](removeClient): Removing client...", safeSocket);
	
	userRemoveBySocket(safeSocket);
	if (code != 3){
		sendUserRemoved(code, safeName);
	}
	closeThread(safeSocket, safeThread);		
}

int sendNotifyMsg(User *self, int key){
	bool broadcast = false;
	char *errorMsg;
	switch(key)
	{
		case NO_PERMISSION:{
			errorMsg = "You have to be an admin to execute commands!";
			break;	
		}
		case ALREADY_PAUSED:{
			errorMsg = "The server is already paused!";
			break;	
		}
		case ALREADY_RESUMED:{
			errorMsg = "The server has already resumed operation!";
			break;	
		}
		case USER_NOT_FOUND:{
			errorMsg = "The requested user doesn't exist!";
			break;	
		}
		case CANT_KICK_SELF:{
			errorMsg = "You can't kick the admin(yourself)!";
			break;
		}
		case PAUSED:{
			errorMsg = "The server was paused by an admin!";
			broadcast = true;
			break;
		}
		case RESUMED:{
			errorMsg = "The server resumed operation!";
			broadcast = true;
			break;
		}
		case MSQ_FULL:{
			errorMsg = "Couldn't process Message. The message queue is full!";
			broadcast = false;
			break;
		}
		case UNDEFINED_COMMAND:{
			errorMsg = "Entered command is unkown!";
			broadcast = false;
			break;
		}
		default:{
			errorMsg = "Unknown Error!";
			errorPrint("[Socket %d](sendNotifyMsg): Reached default case.",self->socket);
			break;
		}
	}
	
	Message permissionErrorMSg = createServer2Client("\0", errorMsg, strlen(errorMsg));
	
	if(!broadcast){
		int tmp = networkSend(self->socket, &permissionErrorMSg);
		if (tmp<0){
			errorPrint("[Socket %d](sendNotifyMsg): Could not send error.", self->socket);
			return -1;
		}
	}else {
		broadcastMessage(&permissionErrorMSg);
	}
	return 1;
}

int handleCommands(Message buffer, User *self)
{
	char text[buffer.header.length];
	strncpy(text, buffer.body.c2s.text,buffer.header.length);

	if(text[0] == '/'){
		if(!strcmp(self->name,ADMIN_NAME)){
			//Has Permission, check for the commands
			
			//Pause
			if(!strncmp(text, COMMAND_PAUSE, strlen(COMMAND_PAUSE))){
				if(paused){
					//Already paused
					sendNotifyMsg(self, ALREADY_PAUSED);
					return 1;
				}
				pauseAgent();
				paused = true;
				
				infoPrint("(handleCommands): Paused Server");
				sendNotifyMsg(self, PAUSED);
				
				return 2;	
			}
			//Resume
			if(!strncmp(text, COMMAND_RESUME, strlen(COMMAND_RESUME))){
				if(!paused){
					//Already paused
					sendNotifyMsg(self, ALREADY_RESUMED);
					return 1;
				}
				resumeAgent();
				paused = false;
				
				infoPrint("(handleCommands): Resumed Operation");
				sendNotifyMsg(self, RESUMED);
				
				return 2;	
			}
			//kick
			if(!strncmp(text, COMMAND_KICK, strlen(COMMAND_KICK))){
				//Get name
				int length = buffer.header.length;
				char kickUserName[length - (strlen(COMMAND_KICK)+1)];
				//+1 for space
				strncpy(kickUserName, text + strlen(COMMAND_KICK)+1, sizeof(kickUserName));
				
				//check if name is admin
				if(!strncmp(self->name, kickUserName, strlen(self->name))){
					sendNotifyMsg(self, CANT_KICK_SELF);
					return 1;
				}
				
				//Get user
				User *kickedUser = userFindName(kickUserName, true);
				if (kickedUser == NULL){
					sendNotifyMsg(self, USER_NOT_FOUND);	
					return 1;
				}
				
				//Kick user
				//User already generates User kicked message
				infoPrint("[Socket %d](handleCommands): Kicking user: %s",kickedUser->socket, kickedUser->name);
				removeClient(kickedUser,1);
				return 2;	
			}
			sendNotifyMsg(self, UNDEFINED_COMMAND);
			return 1;	
		}else{
			//No Permission, sending error Message!
			sendNotifyMsg(self, NO_PERMISSION);
		}
		return 1;
	}
	return -1;
}

int validateName(char *name)
{	
	for(size_t i=0; i<strlen(name); i=i+1){
		char c = name[i];
		if(c<33 || c>126){
			return -1;
		}else{
			
			if(c == '\''){ return -1;}
			if(c == '"'){ return -1;}
			if(c == '`'){ return -1;}
		}
	}
	return 1;
}

User *handleLogin(Message buffer, int clientSocket)
{
	int tmp;
	tmp = networkReceive(clientSocket, &buffer);
	if (tmp != 1){
		return NULL;
	}
	//Check Version
	if(buffer.body.lrq.version != VERSION){
		errorPrint("[Socket %d](handleLogin): Version numbers don't match; %u != %u. Closing...", clientSocket, buffer.body.lrq.version, VERSION);
		sendLoginResponse(clientSocket, LRE_PROTOCOLMISMATCH);
		return NULL;	
	}
	//Check if characteres in name are right
	if (validateName(buffer.body.lrq.name) == -1){
		errorPrint("[Socket %d](handleLogin): Username contains invalid characteres. Closing...", clientSocket);
		sendLoginResponse(clientSocket, LRE_NAMEINVALID);
		return NULL;
	}
	//Check Length
	if (sizeof(buffer.body.lrq.name) > NAME_MAX){
		errorPrint("[Socket %d](handleLogin): Username is to long. Closing...", clientSocket);
		sendLoginResponse(clientSocket, LRE_OTHER);
		return NULL;
	}
	
	//Check if name already exists.
	if (userFindName(buffer.body.lrq.name, false) != NULL){
		errorPrint("[Socket %d](handleLogin): User with that name already exist. Closing...", clientSocket);
		sendLoginResponse(clientSocket, LRE_NAMETAKEN);
		return NULL;
	}
	
	User *self = userAdd(clientSocket,pthread_self());
	if (self == NULL)
	{
		errorPrint("[Socket %d](handleLogin): Could not create user.", clientSocket);
		return NULL;
	}

	//size_t nameLength = strlen(buffer.body.lrq.name);
	setName(self, buffer.body.lrq.name, strlen(buffer.body.lrq.name));
	//Send LRE
	sendLoginResponse(self->socket, LRE_SUCESS);
	//Send AUD
	sendUserAdded(self->name);
	//Get the other users for self
	getOtherUsers(self);
	//userForEach(printUser);
	return self;
}

void *clientthread(void *arg)
{
	User *self;
	int clientSocket = (intptr_t) arg;
	int tmp;
	Message buffer; 

	//Create Message Queue
	if(messageQueue == -1){
		errnoPrint("[Socket %d](clientthread): Could not get messageQueue.",clientSocket);
	}
	
	infoPrint("[Socket %d](clientthread): ClientThread created.",clientSocket);
	
	//Handle login
	self = handleLogin(buffer, clientSocket);
	if (self == NULL){
		errorPrint("[Socket %d](clientthread): Could not log user in.", clientSocket);
		closeThread(clientSocket, pthread_self());
		return NULL;
	}
	infoPrint("[Socket %d](clientthread): User %s logged in.", self->socket, self->name);
	
	//Handle Messages
	for(;;)
	{
		tmp = networkReceive(clientSocket, &buffer);
		if (tmp <= 0){
			removeClient(self,0);
			return NULL;
		}

		int isCommand = handleCommands(buffer, self);
		if(tmp > 0 && isCommand == -1){
			//Create new Message to avoid override
			char sender[strlen(self->name)];
			strcpy(sender,self->name);
			sender[sizeof(sender)] = '\0';
			Message toBroadcast = createServer2Client(sender, buffer.body.c2s.text, buffer.header.length);
			
			//add message to broadcastAgent, timedsend so to detect full.
			// https://man7.org/linux/man-pages/man3/mq_send.3.html
			struct timespec time;
		   	time.tv_sec = 0;
		   	time.tv_nsec = 200;
			tmp = mq_timedsend(messageQueue, (const char *) &toBroadcast, sizeof(Message), 1, &time); 
			if(tmp != 0){
				infoPrint("[Socket %d](clientthread): Tried to enter message into full queue.", self->socket);
				sendNotifyMsg(self, MSQ_FULL);
			}
		}	
	}
	//Should not reach
	removeClient(self,0);
	return NULL;
}
