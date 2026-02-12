#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <netinet/ip.h>
#include <sys/select.h>
#include <sys/socket.h>


typedef struct s_client
{
    int id;
    char *msg;
}  t_client;

t_client clients[1024];
fd_set curr, cpyread, cpywrite;
int maxfd = 0, g_sockfd = 0, nextid = 0;
char buff[424242], temp[424220];

void fatal()
{
	write(2, "Fatal error\n", 12);
    exit(1); // ERROR: Must exit with status 1, not 0. Subject says "exit with status 1" for fatal errors
}

void send_all(int sender, char *msg)
{
    for(int fd = 0; fd <= maxfd; fd++)
    {
        if(FD_ISSET(fd, &curr) && fd != sender && fd != g_sockfd)
            send(fd, msg, strlen(msg), 0); // ERROR: sizeof(msg) returns pointer size (8 bytes), not string length. Use strlen(msg) to send the actual message
    }
}


int init_server(char *port)
{
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if(sockfd < 0) fatal();

    maxfd = sockfd;
    g_sockfd = sockfd;

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(2130706433);
    addr.sin_port = htons(atoi(port));

    if(bind(sockfd, (struct sockaddr *)&addr, sizeof(addr)) < 0) fatal();
    if(listen(sockfd, 128) < 0) fatal();

    FD_ZERO(&curr);
    FD_SET(sockfd, &curr);

    return sockfd;
}


void disconnect_client(int fd)
{
    sprintf(buff, "server: client %d just left\n", clients[fd].id);
    send_all(fd, buff);
    FD_CLR(fd, &curr);
    free(clients[fd].msg);
    clients[fd].msg = NULL;
    close(fd);
}

void accept_client(int sockfd)
{
    int client = accept(sockfd, NULL, NULL);
    if(client < 0) return;

    if(client > maxfd) maxfd = client;
    clients[client].id = nextid++;
    clients[client].msg = NULL;
    FD_SET(client, &curr);
    sprintf(buff, "server: client %d just arrived\n", clients[client].id);
    send_all(client, buff);

}


void process_client_server_message(int fd)
{
    int n = recv(fd, temp, sizeof(temp) - 1, 0);
    if(n <= 0)
    {
        disconnect_client(fd);
        return ;
    }

    temp[n] = '\0';
    char *full_msg;

    if(clients[fd].msg)
    {
        int prevlen = strlen(clients[fd].msg);
        full_msg = malloc(prevlen + n + 1);
        if(!full_msg) fatal();
        strcpy(full_msg, clients[fd].msg);
        strcat(full_msg, temp);
        free(clients[fd].msg);
        clients[fd].msg = NULL;
    }
    else
    {
        full_msg = temp;
    }

    char *start = full_msg;
    char *nl;

    while((nl = strchr(start, '\n')))
    {
        *nl = '\0';
		sprintf(buff, "client %d: %s\n", clients[fd].id, start);
        send_all(fd, buff);
        start = nl + 1;
    }

    if(*start)
    {
        clients[fd].msg = malloc(strlen(start) + 1);
        if(!clients[fd].msg) fatal();
        strcpy(clients[fd].msg, start);
    }
    if(full_msg != temp)
    {
        free(full_msg);
        full_msg = NULL;
    }
}

void process_fds(int sockfd)
{
    for(int fd = 0; fd <= maxfd; fd++)
    {
        if(!FD_ISSET(fd, &cpyread)) continue;
        if(fd == sockfd) accept_client(sockfd);
        else
        {
            process_client_server_message(fd);
        }
    }
}

int main(int ac, char **av)
{
    if(ac != 2)
    {
        write(2, "Wrong number of arguments\n", 26); // ERROR: Message must be "Wrong number of arguments\n", not "arg error\n" per subject requirements
        exit(1);
    }

    int sockfd = init_server(av[1]);

    while(1)
    {
        cpyread = cpywrite = curr;
        if(select(maxfd + 1, &cpyread, &cpywrite, NULL, NULL) < 0) continue;
        process_fds(sockfd);
    }
    return 0;
}
