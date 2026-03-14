#include <sys/socket.h>
#include <netinet/in.h>
#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct Client_s {
	int fd;
	char* username;
	char* ip;
} Client;

ssize_t response_code = 1;

void* receiver(void* args)
{
	Client* client = (Client*) args;
	response_code = 1;
	char buffer[1024];
	while ((response_code = recv(client->fd, &buffer, 1024, 0)) > 0)
	{
		if (client->username == NULL)
		{
			buffer[response_code - 1] = '\0';
			client->username = strndup(buffer, response_code);
			printf("\033[2K\r");
			printf("app> %s has joined from %s\n", client->username, client->ip);
			printf("server> ");
			fflush(stdout);
			continue;
		}
		printf("\033[2K\r");
		printf("%s@%s> %s", client->username, client->ip, buffer);
		printf("server> ");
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

	int socket_fd = socket(AF_INET, SOCK_STREAM, 0);

	struct sockaddr_in address;
	address.sin_family = AF_INET;
	address.sin_port = htons(8080);
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	printf("Server listening to: %s:8080\n", inet_ntoa(address.sin_addr));

	bind(socket_fd, (struct sockaddr *) &address, sizeof(struct sockaddr_in));
	listen(socket_fd, 20);

	while (1)
	{
		struct sockaddr_in client_address;
		socklen_t client_address_length = sizeof(client_address);

		Client* client = malloc(sizeof(Client));
		client->fd = accept(socket_fd, (struct sockaddr *) &client_address, &client_address_length);
		client->username = NULL;
		client->ip = strdup(inet_ntoa(client_address.sin_addr));

		pthread_t receiver_thread;
		pthread_create(&receiver_thread, NULL, receiver, client);

		while (1)
		{
			printf("server> ");
			message_length = getline(&message, &buffer_length, stdin);
			if (response_code == 0)
			{
				printf("%s@%s has closed the connection.\n", client->username, client->ip);
				break;
			}
			send(client->fd, message, message_length, 0);
		}

		pthread_join(receiver_thread, NULL);
		close(client->fd);
		free(client->username);
		free(client->ip);
		free(client);
	}

	free(message);
	close(socket_fd);

	return (0);
}
