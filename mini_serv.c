#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <netinet/ip.h>
#include <sys/select.h>

typedef struct s_client {
	int		id;
	char	*msg;
}	t_client;

t_client	clients[1024];
fd_set		curr, cpy_read, cpy_write;
int			maxfd = 0, next_id = 0, g_sockfd = 0;
char		buf[424242], tmp[424220];

// Error handler
void fatal() {
	write(2, "Fatal error\n", 12);
	exit(1);
}

// Broadcast message to all clients except sender
void send_all(int sender, char *msg) {
	for (int fd = 0; fd <= maxfd; fd++)
		if (FD_ISSET(fd, &curr) && fd != sender && fd != g_sockfd)
			send(fd, msg, strlen(msg), 0);
}

// Initialize server socket
int init_server(char *port) {
	int sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd < 0) fatal();
	maxfd = sockfd;
	g_sockfd = sockfd;

	struct sockaddr_in addr;
	bzero(&addr, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(2130706433);
	addr.sin_port = htons(atoi(port));

	if (bind(sockfd, (struct sockaddr *)&addr, sizeof(addr)) < 0) fatal();
	if (listen(sockfd, 128) < 0) fatal();

	FD_ZERO(&curr);
	FD_SET(sockfd, &curr);
	return sockfd;
}

// Accept new client connection
void accept_client(int sockfd) {
	int client = accept(sockfd, NULL, NULL);
	if (client < 0) return;
	
	if (client > maxfd) maxfd = client;
	clients[client].id = next_id++;
	clients[client].msg = NULL;
	FD_SET(client, &curr);
	
	sprintf(buf, "server: client %d just arrived\n", clients[client].id);
	send_all(client, buf);
}

// Handle client disconnect
void disconnect_client(int fd) {
	sprintf(buf, "server: client %d just left\n", clients[fd].id);
	send_all(fd, buf);
	FD_CLR(fd, &curr);
	free(clients[fd].msg);
	clients[fd].msg = NULL;
	close(fd);
}

// Handle incoming data from client - send immediately without unnecessary buffering
void handle_client_message(int fd) {
	int n = recv(fd, tmp, sizeof(tmp) - 1, 0);
	
	if (n <= 0) {
		disconnect_client(fd);
		return;
	}
	
	tmp[n] = '\0';
	
	// Combine with any previous incomplete message
	char *full_msg;
	if (clients[fd].msg) {
		int prev_len = strlen(clients[fd].msg);
		full_msg = malloc(prev_len + n + 1);
		if (!full_msg) fatal();
		strcpy(full_msg, clients[fd].msg);
		strcat(full_msg, tmp);
		free(clients[fd].msg);
		clients[fd].msg = NULL;
	} else {
		full_msg = tmp;
	}
	
	char *start = full_msg;
	char *nl;
	
	// Process each line immediately as it comes in
	while ((nl = strchr(start, '\n'))) {
		*nl = '\0';
		sprintf(buf, "client %d: %s\n", clients[fd].id, start);
		send_all(fd, buf);
		start = nl + 1;
	}
	
	// Keep only incomplete line (no \n at end) for next recv
	if (*start) {
		int len = strlen(start);
		clients[fd].msg = malloc(len + 1);
		if (!clients[fd].msg) fatal();
		strcpy(clients[fd].msg, start);
	}
	
	if (full_msg != tmp)
		free(full_msg);
}

// Process all ready file descriptors
void process_fds(int sockfd) {
	for (int fd = 0; fd <= maxfd; fd++) {
		if (!FD_ISSET(fd, &cpy_read)) continue;
		
		if (fd == sockfd)
			accept_client(sockfd);
		else
			handle_client_message(fd);
	}
}

int main(int ac, char **av) {
	if (ac != 2) {
		write(2, "Wrong number of arguments\n", 26);
		exit(1);
	}

	int sockfd = init_server(av[1]);

	while (1) {
		cpy_read = cpy_write = curr;
		if (select(maxfd + 1, &cpy_read, &cpy_write, NULL, NULL) < 0) 
			continue;
		process_fds(sockfd);
	}
	return 0;
}
