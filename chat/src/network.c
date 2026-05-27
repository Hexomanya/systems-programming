#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <time.h>
#include "network.h"
#include "user.h"
#include "util.h"

const char *serverName = "Bananenserver";


Message createServer2Client(const char *sender, const char *text, size_t textLength)
{
	Message newBuffer;
	newBuffer.header.type = 3; //S2C
	newBuffer.body.s2c.timestamp = hton64u(time(NULL));
	strcpy(newBuffer.body.s2c.originalSender, sender);
	memcpy(newBuffer.body.s2c.text, text, textLength);
	newBuffer.header.length = htons(sizeof(newBuffer.body.s2c.timestamp)
                    + sizeof(newBuffer.body.s2c.originalSender)
                    + textLength);
	return newBuffer;
}

int sendUserRemoved(uint8_t code, char *name)
{
	
	Message buffer;
	buffer.header.type = 5; //URM
	buffer.body.urm.timestamp = hton64u(time(NULL));
	buffer.body.urm.code = code;
	size_t nameLength = strlen(name);
	strncpy(buffer.body.urm.name, name, nameLength);
	buffer.header.length = htons(sizeof(buffer.body.urm.timestamp)
		+sizeof(buffer.body.urm.code)
		+nameLength);
		
	broadcastMessage(&buffer);
	return 1;
}

int sendUserAdded(const char *name)
{
	Message buffer;
	buffer.header.type = 4; //UAD
	//https://linux.die.net/man/2/time
	buffer.body.uad.timestamp = hton64u(time(NULL));
	size_t nameLength = strlen(name);
	strncpy(buffer.body.uad.name, name, nameLength);
	buffer.header.length = htons(sizeof(buffer.body.uad.timestamp)
		+nameLength);
	broadcastMessage(&buffer);
	return 1;
}

int sendLoginResponse(int clientSocket, uint8_t code)
{
	Message buffer;
 	buffer.body.lre.code = code;
 	buffer.header.type = 1; //LRE
 	buffer.body.lre.magic = htonl(MAGIC_RESPONSE);
 	//Cut null termination
 	size_t nameLength = strlen(serverName); 
 	strncpy(buffer.body.lre.sName, serverName, nameLength);
 	buffer.header.length = htons(sizeof(buffer.body.lre.magic)
	 	+ sizeof(buffer.body.lre.code)
	 	+ nameLength);
 	
 	int tmp = networkSend(clientSocket, &buffer);
 	return tmp; 
}


ssize_t checkType(int clientSocket, MessageHeader *bufferHeader)
{
	//Can not be <0 because of data type
	if(bufferHeader->type > 5){
		errorPrint("[Socket %d](checkType): Undefiended Type, Type out of bounds; Type: %u", clientSocket,bufferHeader->type);
		return -1;
	}
	return 1;
}

ssize_t checkRecv (ssize_t tmp, int clientSocket, size_t size)
{
	/* https://man7.org/linux/man-pages/man2/recvmsg.2.html */
	if (tmp == -1){
		errnoPrint("[Socket %d](checkRecv): Receiving Message failed.",clientSocket);
		return tmp;
	}
	if (tmp == 0){
		infoPrint("[Socket %d](checkRecv): Shutdown, (End of File).", clientSocket);
		return tmp;
	}
	if (tmp < (ssize_t) size){
		errorPrint("[Socket %d](checkRecv): Did not receive whole message: %zi < %zu", clientSocket, tmp, size);
		return -1;
	}
	if (tmp == (ssize_t) size){
		return 1;
	}
	//Should not reach
	errorPrint("[Socket %d](checkRecv): Reached end: tmp: %zi; size: %zu",clientSocket,tmp,size);
	return -1;
}

ssize_t getBody(int clientSocket, Message *buffer)
{
	switch(buffer->header.type)
	{
		//Server only receives LRQ & C2S
		//Login Request
		case 0: {
			//Get Body
			ssize_t tmp = recv(clientSocket, &buffer->body.lrq, buffer->header.length, MSG_WAITALL);
			//Check if answer is valid.
			tmp = checkRecv(tmp, clientSocket, buffer->header.length);
			if (tmp != 1){return tmp;}
			
			//Check Magic
			buffer->body.lrq.magic = ntohl(buffer->body.lrq.magic);
			if(buffer->body.lrq.magic != MAGIC_REQUEST){
				errorPrint("[Socket %d, Type %u](getBody): Magic numbers don't match; %u != %u",clientSocket, buffer->header.type, buffer->body.lrq.magic, MAGIC_REQUEST);
				return -1;
			}
			//Name & Version gets Checked in clienThread
			return 1;
		}
		//Client2Server
		case 2: {
			//Get Body
			ssize_t tmp = recv(clientSocket, &buffer->body.c2s.text, buffer->header.length, MSG_WAITALL);
			//Check if answer is valid.
			tmp = checkRecv(tmp, clientSocket, buffer->header.length);
			if (tmp != 1){return tmp;}
			
			return 1;
		}
		default: {
			//Should not be reached.
			errorPrint("[Socket %d](getBody): Reached default case.", clientSocket);
			return -1;
		}
	}
}

ssize_t getHeader(int clientSocket, MessageHeader *bufferHeader)
{
	ssize_t tmp;
	size_t size = sizeof(bufferHeader->type);
	
	//Get Type
	tmp = recv(clientSocket, &bufferHeader->type, size, MSG_WAITALL);
	//Check if answer is valid.
	tmp = checkRecv(tmp, clientSocket, size);
	if (tmp != 1){return tmp;}
	
	//Get Length
	size = sizeof(bufferHeader->length);
	tmp = recv(clientSocket, &bufferHeader->length, size, MSG_WAITALL);
	//Check if answer is valid.
	tmp = checkRecv(tmp, clientSocket, size);
	if (tmp != 1){return tmp;}
	
	//Convert length & Check data
	bufferHeader->length = ntohs(bufferHeader->length);
	
	if (checkType(clientSocket, bufferHeader)){return 1;}
	return -1;
}

int networkReceive(int clientSocket, Message *buffer)
{
	ssize_t tmp;
	//ntohs, ntohl
	//Get Header (Type & Length) and validate them.
	tmp = getHeader(clientSocket, &buffer->header);
	if(tmp != 1){
		return tmp;
	}
	//Get Body and validate it
	tmp = getBody(clientSocket, buffer);
	if (tmp != 1){return -1;}
	return 1;
	
}

int networkSend(int clientSocket, const Message *buffer)
{
	//htons, htonl: https://man7.org/linux/man-pages/man2/sendto.2.html
	size_t size = sizeof(buffer->header) + htons(buffer->header.length);
	ssize_t tmp = send(clientSocket, buffer, size, MSG_NOSIGNAL);
	if(tmp == -1){
		errnoPrint("[Socket %d](networkSend): Could not send Message.",clientSocket);
		return tmp;
	}
	if (tmp != (ssize_t) size){
		errnoPrint("[Socket %d](networkSend): Did not send whole message: %zi from %zu",clientSocket,tmp,size);
		return -1;
	}
	return 1;
}
