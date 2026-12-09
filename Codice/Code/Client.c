#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include "Server.h"
#include "Login.h"
#include "Ticket.h"

int main() {

    int clientFd, result;
    struct sockaddr_in serverINETAddress;
    struct sockaddr* serverSockAddrPtr = (struct sockaddr*) &serverINETAddress;
    socklen_t serverLen = sizeof(serverINETAddress);
    char buffer[MSG_LEN] = {0};
    
    clientFd = socket(AF_INET, SOCK_STREAM, DEFAULT_PROTOCOL);
    serverINETAddress.sin_family=AF_INET;
    serverINETAddress.sin_port=htons(PORT);
    serverINETAddress.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    
    int pid = getpid();
    
    if (connect(clientFd, serverSockAddrPtr, serverLen) == -1) {
        perror("Non è stato possibile connettersi al Server.\n");
        close(clientFd);
        exit(EXIT_FAILURE);
    }

    printf("Connessione al server effettuata.\n");
    write(clientFd, &pid, sizeof(pid));

    while (1) {  
        memset(buffer, 0, MSG_LEN);
        ssize_t n = read(clientFd, &buffer, sizeof(buffer) - 1);
        
        if (n <= 0) {
            if (n == 0) printf("Il Server ha chiuso la connessione.\n");
            else perror("Errore nella ricezione dei dati.\n");
            break;
        }
        
        buffer[n] = '\0';
        printf("%s", buffer);

        if (strchr(buffer, '>')) {
            if (fgets(buffer, sizeof(buffer), stdin) == NULL) break;
            if (write(clientFd, buffer, strlen(buffer)) < 0) perror("Errore nell'invio dei dati.\n");
        }
    }
    
    close(clientFd);
    return 0;
}
