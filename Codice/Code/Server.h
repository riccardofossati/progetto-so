#ifndef SERVER_H
#define SERVER_H

#include <netinet/in.h>
#include "Login.h"
#include "Ticket.h"

#define MAX_LOGIN 50
#define DEFAULT_PROTOCOL 0
#define PORT 1025
#define MSG_LEN 2048

extern int serverFD;
extern int connectedClients;
extern int clientFds[MAX_LOGIN];
extern int clientPid[MAX_LOGIN];
extern struct sockaddr_in serverINETAddress;
extern struct sockaddr* serverSockAddrPtr;
extern socklen_t serverLen;


int manageAgent (int clientFd);
int manageUser (int clientFd, char username[USERNAME_LEN]);
int main();
void serverShutdown(int sig);


#endif
