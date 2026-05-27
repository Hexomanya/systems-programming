#ifndef USER_H_
#define USER_H_
#include <stdbool.h>
#include "network.h"

typedef struct User
 {
	 pthread_t thread; 
	 int socket; 
	 char name[31]; 
	 struct User *prev; 
	 struct User *next;
 } User;

User *userFindName(char *clientName, bool nullTerminated);
User *userAdd(int clientSocket, pthread_t clienT);
void userForEach(void (*func)(User *));
int userRemoveBySocket(int clientSocket);
void userRemove(User *user);
void userRemoveAll(void);
int broadcastMessage(const Message *buffer);
int getOtherUsers(User *self);
void printUser(User *node);
int setName(User *self, char *name, size_t length);

#endif
