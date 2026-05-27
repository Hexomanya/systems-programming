#ifndef CLIENTTHREAD_H
#define CLIENTTHREAD_H

#define COMMAND_PAUSE "/pause"
#define COMMAND_RESUME "/resume"
#define COMMAND_KICK "/kick"
#define ADMIN_NAME "Admin"

enum { 
	//ErrorMsgCodes
	NO_PERMISSION = 0,
	ALREADY_PAUSED = 1,
	ALREADY_RESUMED = 2,
	USER_NOT_FOUND = 3,
	CANT_KICK_SELF = 4,
	PAUSED = 5,
	RESUMED = 6,
	MSQ_FULL = 7,
	UNDEFINED_COMMAND = 8
};

void *clientthread(void *arg);

#endif
