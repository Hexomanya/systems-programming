#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <assert.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <stdbool.h>
#include "user.h"
#include "util.h"
#include "clientthread.h"
#include "network.h"

static pthread_mutex_t userLock = PTHREAD_MUTEX_INITIALIZER;
static User *front = NULL;
static User *back = NULL;
static int listsize = 0; //Debug

void printUser(User *node)
{
	infoPrint("Socket: %d; Thread: %ld; Listsize: %d; Name: %s; \n", node->socket, node->thread, listsize, node->name);
}

void userRemove(User *node)
{
	if(node != NULL){
		pthread_mutex_lock(&userLock);
		if(node == front)
		{
			front = node->next;
		}else {
			node->prev->next = node->next;
		}
		if(node == back)
		{
			back = node->prev;
		}else {
			node->next->prev = node->prev;
		}
		free(node);
		memset(node->name, 0, sizeof(node->name));
		node = NULL;
		listsize = listsize - 1;
		//infoPrint("Removed User from List; Printing all users:");
		//userForEach(printUser);
		pthread_mutex_unlock(&userLock);
	}
}

User *userFindSocket(int *clientSocket)
{
	User *it = front;

	while (it != NULL)
	{
		int checkSocket = (it->socket);
		if(checkSocket == *clientSocket){
			return it;
		}
		it = it->next;
	}
	return NULL;
}
User *userFindName(char *clientName, bool nullTerminated)
{
	User *it = front;
	
	while (it != NULL)
	{
		char *checkName = (it->name);
		if (nullTerminated){
			if(strncmp(checkName, clientName, strlen(checkName)) == 0){
				return it;
			}
		}else {
			if(strcmp(checkName, clientName)==0){
				return it;
			}
		}
		it = it->next;
	}
	return NULL;
}



User *userAdd(int clientSocket, pthread_t clientT)
{
	pthread_mutex_lock(&userLock);
	

	if(userFindSocket(&clientSocket) != NULL)
	{
		errorPrint("[Socket %d]:(userAdd): User already exists.",clientSocket);
		pthread_mutex_unlock(&userLock);
		return NULL;
	}
	
	User* newNode;
	newNode = malloc(sizeof(User));
	if(newNode == NULL){
		errorPrint("[Socket %d]:(userAdd): User malloc failed.",clientSocket);
		pthread_mutex_unlock(&userLock);
		return NULL;
	}
	
	newNode->socket = clientSocket;
	newNode->thread = clientT;

	newNode->prev = back;
	newNode->next = NULL;

	if (front == NULL)
	{
		front = newNode;
	}else {
		back->next = newNode;
	}
	back = newNode;
	listsize = listsize + 1;
	//infoPrint("Added User to List; Printing all users:");
	//userForEach(printUser);
	pthread_mutex_unlock(&userLock);
	return newNode;
}

void userForEach(void (*func)(User *))
{

	User *next;
	for(User *it=front; it!=NULL; it=next)
	{
		next=it->next;
		func(it);
	}	
}

int userRemoveBySocket(int socket)
{
	
	User *node = userFindSocket(&socket);
	if(node == NULL)
	{
		errorPrint("[Socket %d]:(userRemoveBySocket):Couldn't find user to remove. Printing all remaining users:",socket);
		userForEach(printUser);
		return -1;
	}
	userRemove(node);
	return 1;
}

void userRemoveAll(void)
{
	userForEach(userRemove);
}

int broadcastMessage(const Message *buffer){
	pthread_mutex_lock(&userLock);
	User *it = front;
	while (it != NULL)
	{
		int tmp = networkSend(it->socket, buffer);
		if(tmp != 1){
			errorPrint("[Socket %d]:(sendToAll): Could not send Message",it->socket);
		}
		it = it->next;
	}
	pthread_mutex_unlock(&userLock);
	return 1;
}

int getOtherUsers(User *self)
{
	Message buffer;

	buffer.header.type = 4; //UAD
	
	pthread_mutex_lock(&userLock);
	User *it = front;
	while (it != NULL)
	{
		if(it->socket != self->socket){
			buffer.body.uad.timestamp = hton64u(0);
			size_t nameLength = strlen(it->name);
			strncpy(buffer.body.uad.name,it->name,nameLength);
			buffer.header.length = htons(sizeof(buffer.body.uad.timestamp)
				+nameLength);
			int tmp = networkSend(self->socket, &buffer);
			if (tmp != 1){
				errorPrint("[Socket %d](getOtherUsers): User Get Message not send.",it->socket);
			}
		}
		it = it->next;
	}
	pthread_mutex_unlock(&userLock);
	return 1;
}

int setName(User *self, char *name, size_t length)
{
	pthread_mutex_lock(&userLock);
	strncpy(self->name, name, length);
	pthread_mutex_unlock(&userLock);
	return 1;
}







