#ifndef CHAT_PROTOCOL_H
#define CHAT_PROTOCOL_H

#include <stdint.h>

/*
+-------+----------------+----------------+----------------+----------------+------------+-------------+
| Type  |       0        |       1        |       2        |       3        |     4      |      5      |
+-------+----------------+----------------+----------------+----------------+------------+-------------+
| Name  | Login Request  | LoginResponse  | Client2Server  | Server2Client  | UserAdded  | UserRemoved |
|       | (LRQ)          | (LRE)          | (C2S)          | (S2C)          | (UAD)      | (URM)       |
+-------+----------------+----------------+----------------+----------------+------------+-------------+
+---------------------------------------+--------------------------------+
|               LRE Codes               |           URM Codes            |
+---------------------------------------+--------------------------------+
| 0: success                            | 0: Connection closed by client |
| 1: name already taken by another user | 1: Kicked from Server          |
| 2: name invalid                       | 2: Communication error         |                       
| 3: protocol version mismatch          | (3: Doesn't send Message)      |
| 255: other server error               |                                |
+---------------------------------------+--------------------------------+
*/
enum { 
	NAME_MAX = 31,
	TEXT_MAX = 512,
	
	//LRE Codes
	LRE_SUCESS = 0,
	LRE_NAMETAKEN = 1,
	LRE_NAMEINVALID = 2,
	LRE_PROTOCOLMISMATCH = 3,
	LRE_OTHER = 255,
	
	//URM Codes
	URM_CONCLOSED = 0,
	URM_KICKED = 1,
	URM_COMERROR = 2,
	
	//Magic Values
	MAGIC_REQUEST = 0x0badf00d,
	MAGIC_RESPONSE = 0xc001c001,
	
	//Version
	VERSION = 0	 
};

//Message Header (always the same)
typedef struct __attribute__((packed))
{
	uint8_t type;	//type (0-5), 6bits
	uint16_t length; //length, 16 bits	
} MessageHeader;

//LoginRequest Body (LRQ); type = 0
typedef struct __attribute__((packed))
{
	uint32_t magic;	// always 0x0badf00d	
	uint8_t version;	//currently 0
	char name[NAME_MAX];	//Requested user name, not null-terminated		
} LoginRequestBody;

//LoginResponse Body (LRE); type = 1
typedef struct __attribute__((packed))
{
	uint32_t magic;	// always 0xc001c001	
	uint8_t code;		// defined at enum
	char sName[NAME_MAX];	//Name of the server, not null-terminated	
} LoginResponseBody;

//Client2Server Body (C2S); type = 2
typedef struct __attribute__((packed))
{
	char text[TEXT_MAX];	// Message text as UTF-8 bytes, not null-terminated.		
} Client2ServerBody;

//Server2Client Body (S2C); type = 3
typedef struct __attribute__((packed))
{
	uint64_t timestamp;	// Server timestamp as seconds since 1970-01-01 00:00:00 UTC. Always transferred as Coordinated Universal Time.
	char originalSender[NAME_MAX+1];	//User name of the original sender, null-terminated.
	char text[TEXT_MAX]; 	//Message text as UTF-8 bytes, not null-terminated.
} Server2ClientBody;

//UserAdded Body (UAD); type = 4
typedef struct __attribute__((packed))
{
	uint64_t timestamp;	// Server timestamp as seconds since 1970-01-01 00:00:00 UTC. Always transferred as Coordinated Universal Time.
	char name[NAME_MAX];	//Name of the new user, not null-terminated.
} UserAddedBody;

//UserRemoved Body (URM); type = 5
typedef struct __attribute__((packed))
{
	uint64_t timestamp;	// Server timestamp as seconds since 1970-01-01 00:00:00 UTC. Always transferred as Coordinated Universal Time.
	uint8_t code;		// defined at enum
	char name[NAME_MAX];	//Name of the removed user, not null-terminated.
} UserRemovedBody;

//Union to MessageBody
typedef union {
	LoginRequestBody lrq;
	LoginResponseBody lre;
	Client2ServerBody c2s;
	Server2ClientBody s2c;
	UserAddedBody uad;
	UserRemovedBody urm;
} MessageBody;

//New Message with Header and Body
typedef struct __attribute__((packed))
{
	MessageHeader header;
	MessageBody body;
} Message;

int networkReceive(int clientSocket, Message *buffer);
int networkSend(int clientSocket, const Message *buffer);
int sendLoginResponse(int clientSocket, uint8_t code);
int sendUserAdded(const char *name);
int sendUserRemoved(uint8_t code, char *name);
Message createServer2Client(const char *sender, const char *text, size_t textLength);


#endif
