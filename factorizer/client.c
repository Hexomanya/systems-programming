#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <inttypes.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

static int connectToOneOf(const struct addrinfo *addressList)
{
	const struct addrinfo *position;

	for(position = addressList; position != NULL; position = position->ai_next)
	{
		if(position->ai_family == AF_INET)
		{
			const struct sockaddr_in *ip4 = (const struct sockaddr_in *)(position->ai_addr);
			char addressBuffer[INET_ADDRSTRLEN];
			if(inet_ntop(AF_INET, &(ip4->sin_addr), addressBuffer, sizeof(addressBuffer)) != NULL)
				fprintf(stderr, "Connecting to %s (IPv4)...\n", addressBuffer);
		}
		else if(position->ai_family == AF_INET6)
		{
			const struct sockaddr_in6 *ip6 = (const struct sockaddr_in6 *)(position->ai_addr);
			char addressBuffer[INET6_ADDRSTRLEN];
			if(inet_ntop(AF_INET6, &(ip6->sin6_addr), addressBuffer, sizeof(addressBuffer)) != NULL)
				fprintf(stderr, "Connecting to %s (IPv6)...\n", addressBuffer);
		}

		int socketFd = socket(position->ai_family, position->ai_socktype, position->ai_protocol);
		if(socketFd != -1)
		{
			if(connect(socketFd, position->ai_addr, position->ai_addrlen) != -1)
			{
				fprintf(stderr, "Connected.\n");
				return socketFd;
			}
			else
			{
				fprintf(stderr, "Failed: %s\n", strerror(errno));
				close(socketFd);
			}
		}
		else
		{
			fprintf(stderr, "Cannot create socket: %s\n", strerror(errno));
		}
	}

	fprintf(stderr, "Cannot connect to server!\n");
	return -1;
}

static int connectToServer(const char *host, const char *port)
{
	struct addrinfo hints;
	struct addrinfo *result;

	memset(&hints, 0, sizeof(hints));
	hints.ai_flags = AI_NUMERICSERV | AI_ADDRCONFIG | AI_V4MAPPED;
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;

	int rc = getaddrinfo(host, port, &hints, &result);

	switch(rc)
	{
		case 0:
			rc = connectToOneOf(result);
			freeaddrinfo(result);
			return rc;

		case EAI_SYSTEM:
			fprintf(stderr, "Cannot resolve network address: %s\n", strerror(errno));
			return -1;

		default:
			fprintf(stderr, "Cannot resolve network address: %s\n", gai_strerror(rc));
			return -1;
	}
}

static void usage(const char *argv0)
{
	fprintf(stderr, "Usage: %s [-h HOST] [-p PORT] NUMBER\n", argv0);
	fprintf(stderr, "  -h HOST  hostname or IP address of the server (default: localhost)\n");
	fprintf(stderr, "  -p PORT  port to use (default: 44444)\n");
	fprintf(stderr, "  NUMBER   the number passed to the server to factorize (mandatory)\n");
}

static int sendNumber(int sock, uint64_t number)
{
	if(send(sock, &number, sizeof(number), MSG_NOSIGNAL) != (ssize_t)sizeof(number))
		return -1;

	return 0;
}

static int xrecv(int sock, void *buf, size_t n, const char *what)
{
	ssize_t res = recv(sock, buf, n, MSG_WAITALL);

	if(res == -1)
	{
		fprintf(stderr, "Error receiving %s: %s\n", what, strerror(errno));
		return -1;
	}

	if(res == 0)
	{
		fprintf(stderr, "Server closed the connection before sending %s!\n", what);
		return -1;
	}

	if(res != (ssize_t)n)
	{
		fprintf(stderr, "Expected %zu bytes for %s received from the server, got only %zi!\n",
				n, what, res);
		return -1;
	}

	return 0;
}

static int receiveAndPrintFactors(int sock)
{
	uint8_t count;
	if(xrecv(sock, &count, sizeof(count), "the number of factors") == -1)
		return -1;

	fprintf(stderr, "Okay, receiving %"PRIu8 " factors.\n", count);

	for(uint32_t i=0U; i<count; ++i)
	{
		uint64_t factor;
		if(xrecv(sock, &factor, sizeof(factor), "a factor") == -1)
			return -1;

		printf("%"PRIu64 "\n", factor);
	}

	return 0;
}

int main(int argc, char **argv)
{
	const char *host = "localhost";
	const char *port = "44444";

	int currentParam;
	while((currentParam = getopt(argc, argv, "h:p:")) != -1)
	{
		switch(currentParam)
		{
			case 'h':
				host = optarg;
				break;

			case 'p':
				port = optarg;
				break;

			case '?':
				usage(argv[0]);
				return EXIT_FAILURE;

			default:
				fprintf(stderr, "BUG: Unhandled command line option -%c\n", currentParam);
				break;
		}
	}

	if(optind != argc-1)
	{
		usage(argv[0]);
		return EXIT_FAILURE;
	}

	char *endptr;
	unsigned long long number = strtoull(argv[optind], &endptr, 10);
	if(endptr == argv[optind] || *endptr != '\0' || number > UINT64_MAX)
	{
		fprintf(stderr, "Invalid number \"%s\"!\n", argv[optind]);
		return EXIT_FAILURE;
	}

	const int sock = connectToServer(host, port);
	if(sock == -1)
		return EXIT_FAILURE;

	fprintf(stderr, "Sending number %llu to the server...\n", number);
	if(sendNumber(sock, (uint64_t)number) == -1)
	{
		perror("Error sending number");
		close(sock);
		return EXIT_FAILURE;
	}

	fputs("Waiting for server...\n", stderr);
	if(receiveAndPrintFactors(sock) == -1)
	{
		close(sock);
		return EXIT_FAILURE;
	}

	close(sock);
}
