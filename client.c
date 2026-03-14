#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>

ssize_t response_code = 1;

void* receiver(void* args)
{
	int socket_fd = (int)(intptr_t) args;
	char buffer[1024];
	while ((response_code = recv(socket_fd, &buffer, 1024, 0)) > 0)
	{
		printf("\033[2K\r");
		printf("server> %s", buffer);
		printf("me> ");
		fflush(stdout);
		memset(&buffer, 0, 1024);
	}
	return (NULL);
}

int main()
{
	char* message = NULL;
	size_t buffer_length = 0;
	ssize_t message_length;
	char* username = NULL;

	int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
	
	struct sockaddr_in socket_address;
	socket_address.sin_family = AF_INET;
	socket_address.sin_port = htons(8080);
	socket_address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	
	connect(socket_fd,(struct sockaddr*) &socket_address, sizeof(struct sockaddr_in));

	pthread_t receiver_thread;
	pthread_create(&receiver_thread, NULL, receiver, (void*)(intptr_t) socket_fd);	

	while (1)
	{
		if (username == NULL)
		{
			printf("Enter username: ");
			message_length = getline(&username, &buffer_length, stdin);
			if (response_code == 0)
			{
				printf("Server has closed the connection.\n");
				break;
			}
			send(socket_fd, username, message_length, 0);
		}
		printf("me> ");
		message_length = getline(&message, &buffer_length, stdin);
		if (response_code == 0)
		{
			printf("Server has closed the connection.\n");
			break;
		}
		send(socket_fd, message, message_length, 0);
	}

	pthread_detach(receiver_thread);
	free(username);
	free(message);
	close(socket_fd);

	return (0);
}
