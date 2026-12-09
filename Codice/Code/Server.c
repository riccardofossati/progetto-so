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

int serverFD;
int connectedClients = 0;
int clientFds[MAX_LOGIN];
int clientPid[MAX_LOGIN];
struct sockaddr_in serverINETAddress;
struct sockaddr* serverSockAddrPtr;
socklen_t serverLen;

int manageUser(int clientFd, char username[USERNAME_LEN]) {
    
    Ticket ticketTmp;
    char buffer[MSG_LEN] = {0};   

    while (1) {
    
        const char *menu =
            "\n--- MENU UTENTE ---\n"
            "1. Mostra tutti i tuoi ticket\n"
            "2. Ricerca un ticket tramite un parametro (titolo, priorità, stato)\n"
            "3. Aggiungi un nuovo ticket\n"
            "4. Esci\n> ";

        if (write(clientFd, menu, strlen(menu)) != (ssize_t)strlen(menu)) return -1;

        memset(buffer, 0, sizeof(buffer));
        ssize_t n = read(clientFd, buffer, sizeof(buffer)-1);
        if (n <= 0) return -1;
        buffer[n] = '\0';
        removeNewline(buffer);

        int menuChoice = atoi(buffer);

        if (menuChoice < 1 || menuChoice > 4) {
            write(clientFd, "Scelta non valida, riprovare.\n", strlen("Scelta non valida, riprovare.\n"));
            continue; 
        }

        switch (menuChoice) {

            case 1:
                showAllUserTickets(clientFd, username);
                break;

            case 2:         
                 const char *menuValue = 
                     "Inserisci il parametro con cui cercare il ticket:\n"
                     "1. Titolo \n"
                     "2. Priorità\n"
                     "3. Stato\n> ";

                 if (write(clientFd, menuValue, strlen(menuValue)) != (ssize_t)strlen(menuValue)) return -1;
                 memset(buffer, 0, sizeof(buffer));
                 n = read(clientFd, buffer, sizeof(buffer)-1);
                 if (n <= 0) return -1;
                 buffer[n] = '\0';
                 removeNewline(buffer);

                 int valueChoice = atoi(buffer);

                 if (valueChoice < 1 || valueChoice > 3) {
                     write(clientFd, "\nScelta non valida, tornerai al menu iniziale.\n", strlen("\nScelta non valida, tornerai al menu iniziale.\n"));
                     continue; 
                 }
                 
                memset(&ticketTmp, 0, sizeof(ticketTmp));       
                strncpy(ticketTmp.Proprietario, username, sizeof(ticketTmp.Proprietario)-1);
                
                switch (valueChoice) {
                    case 1:
                        write(clientFd, "Inserisci il titolo del ticket (da 1 a 50 caratteri) > ", strlen("Inserisci il titolo del ticket (da 1 a 50 caratteri) > "));
                        n = read(clientFd, ticketTmp.Titolo, sizeof(ticketTmp.Titolo)-1);
                        if (n <= 0) return -1;
                        if (n == sizeof(ticketTmp.Titolo)-1 && strchr(ticketTmp.Titolo, '\n') == NULL) {
                            write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                            char readAll[100];
                            while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                            continue;
                        }
                        ticketTmp.Titolo[n] = '\0';
                        removeNewline(ticketTmp.Titolo);   
                        if (strlen(ticketTmp.Titolo) == 0 || strlen(ticketTmp.Titolo) > TITLE_LEN) {
                           write(clientFd, "Inserire un titolo valido (da 1 a 50 caratteri).\n", strlen("Inserire un titolo valido (da 1 a 50 caratteri).\n"));
                           continue;
                        }

                        searchTicketByField(clientFd, username, "Titolo", ticketTmp.Titolo);
                        break;
                        
                    case 2:
                        write(clientFd, "Inserisci la priorità del ticket (Alta, Media, Bassa) > ", strlen("Inserisci la priorità del ticket (Alta, Media, Bassa) > "));
                        n = read(clientFd, ticketTmp.Priorita, sizeof(ticketTmp.Priorita)-1);
                        if (n <= 0) return -1;
                        if (n == sizeof(ticketTmp.Priorita)-1 && strchr(ticketTmp.Priorita, '\n') == NULL) {
                            write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                            char readAll[100];
                            while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                            continue;
                        }
                        ticketTmp.Priorita[n] = '\0';
                        removeNewline(ticketTmp.Priorita);   
                        if (strcmp(ticketTmp.Priorita, "Alta") == 0 || strcmp(ticketTmp.Priorita, "Media") == 0 || strcmp(ticketTmp.Priorita, "Bassa") == 0) {
                           searchTicketByField(clientFd, username, "Priorità", ticketTmp.Priorita);
                        }
                        else {
                           write(clientFd, "\nPriorità errata, inserire un valore tra Alta, Media, Bassa.\nTornerai al menu iniziale.\n",
                           strlen("\nPriorità errata, inserire un valore tra Alta, Media, Bassa.\nTornerai al menu iniziale.\n"));
                           continue;                                        
                        }                   
                        break;
                        
                    case 3:
                        write(clientFd, "Inserisci lo stato del ticket (Aperto, In corso, Chiuso) > ", strlen("Inserisci lo stato del ticket (Aperto, In corso, Chiuso) > "));
                        n = read(clientFd, ticketTmp.Stato, sizeof(ticketTmp.Stato)-1);
                        if (n <= 0) return -1;
                        if (n == sizeof(ticketTmp.Stato)-1 && strchr(ticketTmp.Stato, '\n') == NULL) {
                            write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                            char readAll[100];
                            while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                            continue;
                        }
                        ticketTmp.Stato[n] = '\0';
                        removeNewline(ticketTmp.Stato);  
                        if (strcmp(ticketTmp.Stato, "Aperto") == 0 || strcmp(ticketTmp.Stato, "Chiuso") == 0 || strcmp(ticketTmp.Stato, "In corso") == 0) {
                           searchTicketByField(clientFd, username, "Stato", ticketTmp.Stato);
                        }
                        else {
                           write(clientFd, "\nStato errato, inserire un valore tra Aperto, In corso, Chiuso.\nTornerai al menu iniziale.\n",
                           strlen("\nStato errato, inserire un valore tra Aperto, In corso, Chiuso.\nTornerai al menu iniziale.\n"));
                           continue;                                        
                        }
                       
                        break;
                    
                    default:
                         write(clientFd, "Scelta non valida, tornerai al menu iniziale.\n", strlen("Scelta non valida, tornerai al menu iniziale.\n"));
                }
                
                break;

            case 3:
                memset(&ticketTmp, 0, sizeof(ticketTmp));
                strncpy(ticketTmp.Proprietario, username, sizeof(ticketTmp.Proprietario)-1);

                write(clientFd, "Inserisci il titolo del ticket (da 1 a 50 caratteri) > ", strlen("Inserisci il titolo del ticket (da 1 a 50 caratteri) > "));
                n = read(clientFd, ticketTmp.Titolo, sizeof(ticketTmp.Titolo)-1);
                if (n <= 0) return -1; 
                if (n == sizeof(ticketTmp.Titolo)-1 && strchr(ticketTmp.Titolo, '\n') == NULL) {
                    write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                    char readAll[100];
                    while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                    continue;
                }
                ticketTmp.Titolo[n] = '\0';
                removeNewline(ticketTmp.Titolo);   
                if (strlen(ticketTmp.Titolo) == 0 || strlen(ticketTmp.Titolo) > TITLE_LEN) {
                    write(clientFd, "Inserire un titolo valido (da 1 a 50 caratteri).\n", strlen("Inserire un titolo valido (da 1 a 50 caratteri).\n"));
                    continue;
                }
                
                write(clientFd, "Descrivi il problema (da 1 a 100 caratteri) > ", strlen("Descrivi il problema (da 1 a 100 caratteri) > "));
                n = read(clientFd, ticketTmp.Descrizione, sizeof(ticketTmp.Descrizione)-1);
                if (n <= 0) return -1;
                if (n == sizeof(ticketTmp.Descrizione)-1 && strchr(ticketTmp.Descrizione, '\n') == NULL) {
                    write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                    char readAll[100];
                    while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                    continue;
                }
                ticketTmp.Descrizione[n] = '\0';
                removeNewline(ticketTmp.Descrizione);
                if (strlen(ticketTmp.Descrizione) == 0 || strlen(ticketTmp.Descrizione) > DESC_LEN) {
                    write(clientFd, "Inserire una descrizione valida (da 1 a 100 caratteri).\n", strlen("Inserire una descrizione valida (da 1 a 100 caratteri).\n"));
                    continue;
                }

                strcpy(ticketTmp.Priorita, "Bassa");
                strcpy(ticketTmp.Stato, "Aperto");
                strcpy(ticketTmp.Agente, "Non assegnato");

                if (!addTicket(clientFd, &ticketTmp)) return -1;
                break;
            
            case 4:
                write(clientFd, "Disconnessione in corso...\n", strlen("Disconnessione in corso...\n"));
                sleep(1);
                return -1;          
                
            default:
                write(clientFd, "Scelta non valida, tornerai al menu iniziale.\n", strlen("Scelta non valida, tornerai al menu iniziale.\n"));
        }
    }
}

int manageAgent(int clientFd) {
   
    Ticket ticketTmp;
    char buffer[MSG_LEN] = {0};   

    while (1) {
    
        const char *menu =
            "\n--- MENU AGENTE ---\n"
            "1. Mostra tutti i ticket\n"
            "2. Assegna un agente ad un ticket\n"
            "3. Modifica la priorità di un ticket\n"
            "4. Modifica lo stato di un ticket\n"
            "5. Esci\n> ";

        if (write(clientFd, menu, strlen(menu)) != (ssize_t)strlen(menu)) return -1;

        memset(buffer, 0, sizeof(buffer));
        ssize_t n = read(clientFd, buffer, sizeof(buffer)-1);
        if (n <= 0) return -1;
        buffer[n] = '\0';
        removeNewline(buffer);

        int menuChoice = atoi(buffer);

        if (menuChoice < 1 || menuChoice > 5) {
            write(clientFd, "\nScelta non valida, riprovare.\n", strlen("\nScelta non valida, riprovare.\n"));
            continue;
        }

        switch (menuChoice) {

            case 1:
                showAllTickets(clientFd);
                break;

            case 2:
                memset(&ticketTmp, 0, sizeof(ticketTmp));
                write(clientFd, "Inserisci il proprietario del ticket a cui assegnare l'agente (da 1 a 30 caratteri) > ", strlen("Inserisci il proprietario del ticket a cui assegnare l'agente (da 1 a 30 caratteri) > "));
                n = read(clientFd, ticketTmp.Proprietario, sizeof(ticketTmp.Proprietario)-1);
                if (n <= 0) return -1;
                if (n == sizeof(ticketTmp.Proprietario)-1 && strchr(ticketTmp.Proprietario, '\n') == NULL) {
                    write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                    char readAll[100];
                    while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                    continue;
                }
                ticketTmp.Proprietario[n] = '\0';
                removeNewline(ticketTmp.Proprietario);
                if (strlen(ticketTmp.Proprietario) == 0 || strlen(ticketTmp.Proprietario) > USERNAME_LEN) {
                    write(clientFd, "Inserire un nome valido (da 1 a 30 caratteri).\n", strlen("Inserire un nome valido (da 1 a 30 caratteri).\n"));
                    continue;
                }

                write(clientFd, "Inserisci il titolo del ticket a cui assegnare l'agente > ", strlen("Inserisci il titolo del ticket a cui assegnare l'agente > "));
                n = read(clientFd, ticketTmp.Titolo, sizeof(ticketTmp.Titolo)-1);
                if (n <= 0) return -1;
                if (n == sizeof(ticketTmp.Titolo)-1 && strchr(ticketTmp.Titolo, '\n') == NULL) {
                    write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                    char readAll[100];
                    while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                    continue;
                }
                ticketTmp.Titolo[n] = '\0';
                removeNewline(ticketTmp.Titolo);
                if (strlen(ticketTmp.Titolo) == 0 || strlen(ticketTmp.Titolo) > TITLE_LEN) {
                   write(clientFd, "Inserire un titolo valido (da 1 a 50 caratteri).\n", strlen("Inserire un titolo valido (da 1 a 50 caratteri).\n"));
                   continue;
                }
                
                write(clientFd, "Inserisci il nome dell'agente da assegnare al ticket (da 1 a 30 caratteri) > ", strlen("Inserisci il nome dell'agente da assegnare al ticket (da 1 a 30 caratteri) > "));
                n = read(clientFd, ticketTmp.Agente, sizeof(ticketTmp.Agente)-1);
                if (n <= 0) return -1;
                if (n == sizeof(ticketTmp.Agente)-1 && strchr(ticketTmp.Agente, '\n') == NULL) {
                    write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                    char readAll[100];
                    while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                    continue;
                }                
                ticketTmp.Agente[n] = '\0';
                removeNewline(ticketTmp.Agente);
                if (strlen(ticketTmp.Agente) == 0 || strlen(ticketTmp.Agente) > USERNAME_LEN) {
                    write(clientFd, "Inserire un agente valido (da 1 a 30 caratteri).\n", strlen("Inserire un agente valido (da 1 a 30 caratteri).\n"));
                    continue;
                }
                
                FILE *f = fopen("Login/Agenti.txt", "r");
                
                if (!f) {
                    perror("Errore apertura file");
                    return -1;
                }

                char usernameTemp[USERNAME_LEN], passwordTemp[PASSWORD_LEN];
                int result = -1;
                while (fscanf(f, "%s %s", usernameTemp, passwordTemp) == 2) {
                    if (strcmp(usernameTemp, ticketTmp.Agente) == 0) {
                        fclose(f);
                        result = modifyAssignedAgent(clientFd, ticketTmp.Proprietario, ticketTmp.Titolo, ticketTmp.Agente);
                        break;
                     }
                }
                if(result == -1) {
                    fclose(f);
                    write(clientFd, "Non è stato trovato alcun agente con quel nome.\n", strlen("Non è stato trovato alcun agente con quel nome.\n"));
                }

                break;

            case 3:

                memset(&ticketTmp, 0, sizeof(ticketTmp));
                write(clientFd, "Inserisci l'utente del ticket a cui modificare la priorità > ", strlen("Inserisci l'utente del ticket a cui modificare la priorità > "));
                n = read(clientFd, ticketTmp.Proprietario, sizeof(ticketTmp.Proprietario)-1);
                if (n <= 0) return -1;
                if (n == sizeof(ticketTmp.Proprietario)-1 && strchr(ticketTmp.Proprietario, '\n') == NULL) {
                    write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                    char readAll[100];
                    while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                    continue;
                }    
                ticketTmp.Proprietario[n] = '\0';
                removeNewline(ticketTmp.Proprietario);
                if (strlen(ticketTmp.Proprietario) == 0 || strlen(ticketTmp.Proprietario) > USERNAME_LEN) {
                    write(clientFd, "Inserire uno username valido (da 1 a 30 caratteri).\n", strlen("Inserire uno username valido (da 1 a 30 caratteri).\n"));
                    continue;
                }

                write(clientFd, "Inserisci il titolo del ticket a cui modificare la priorità> ", strlen("Inserisci il titolo del ticket a cui modificare la priorità > "));
                n = read(clientFd, ticketTmp.Titolo, sizeof(ticketTmp.Titolo)-1);
                if (n <= 0) return -1;
                if (n == sizeof(ticketTmp.Titolo)-1 && strchr(ticketTmp.Titolo, '\n') == NULL) {
                    write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                    char readAll[100];
                    while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                    continue;
                }
                ticketTmp.Titolo[n] = '\0';
                removeNewline(ticketTmp.Titolo);
                if (strlen(ticketTmp.Titolo) == 0 || strlen(ticketTmp.Titolo) > TITLE_LEN) {
                   write(clientFd, "Inserire un titolo valido (da 1 a 50 caratteri).\n", strlen("Inserire un titolo valido (da 1 a 50 caratteri).\n"));
                   continue;
                }
                
                write(clientFd, "Inserisci la priorità del ticket (Alta, Media, Bassa) > ", strlen("Inserisci la priorità del ticket (Alta, Media, Bassa) > "));
                n = read(clientFd, ticketTmp.Priorita, sizeof(ticketTmp.Priorita)-1);
                if (n <= 0) return -1;
                if (n == sizeof(ticketTmp.Priorita)-1 && strchr(ticketTmp.Priorita, '\n') == NULL) {
                    write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                    char readAll[100];
                    while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                    continue;
                }
                ticketTmp.Priorita[n] = '\0';
                removeNewline(ticketTmp.Priorita);   
                if (strcmp(ticketTmp.Priorita, "Alta") == 0 || strcmp(ticketTmp.Priorita, "Media") == 0 || strcmp(ticketTmp.Priorita, "Bassa") == 0) {
                    modifyPriority(clientFd, ticketTmp.Proprietario, ticketTmp.Titolo, ticketTmp.Priorita);
                }
                 else {
                    write(clientFd, "\nPriorità errata, inserire un valore tra Alta, Media, Bassa.\nTornerai al menu iniziale.\n",
                    strlen("\nPriorità errata, inserire un valore tra Alta, Media, Bassa.\nTornerai al menu iniziale.\n"));
                    continue;                                        
                 }

                break;
                
            case 4:
            
                memset(&ticketTmp, 0, sizeof(ticketTmp));
                write(clientFd, "Inserisci l'utente del ticket a cui modificare lo stato > ", strlen("Inserisci l'utente del ticket a cui modificare lo stato > "));
                n = read(clientFd, ticketTmp.Proprietario, sizeof(ticketTmp.Proprietario)-1);
                if (n <= 0) return -1;
                if (n == sizeof(ticketTmp.Proprietario)-1 && strchr(ticketTmp.Proprietario, '\n') == NULL) {
                    write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                    char readAll[100];
                    while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                    continue;
                }
                ticketTmp.Proprietario[n] = '\0';
                removeNewline(ticketTmp.Proprietario);
                if (strlen(ticketTmp.Proprietario) == 0 || strlen(ticketTmp.Proprietario) > USERNAME_LEN) {
                    write(clientFd, "Inserire uno username valido (da 1 a 30 caratteri).\n", strlen("Inserire uno username valido (da 1 a 30 caratteri).\n"));
                    continue;
                }

                write(clientFd, "Inserisci il titolo del ticket a cui modificare lo stato > ", strlen("Inserisci il titolo del ticket a cui modificare lo stato > "));
                n = read(clientFd, ticketTmp.Titolo, sizeof(ticketTmp.Titolo)-1);
                if (n <= 0) return -1;
                if (n == sizeof(ticketTmp.Titolo)-1 && strchr(ticketTmp.Titolo, '\n') == NULL) {
                    write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                    char readAll[100];
                    while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                    continue;
                }
                ticketTmp.Titolo[n] = '\0';
                removeNewline(ticketTmp.Titolo);
                if (strlen(ticketTmp.Titolo) == 0 || strlen(ticketTmp.Titolo) > TITLE_LEN) {
                   write(clientFd, "Inserire un titolo valido (da 1 a 50 caratteri).\n", strlen("Inserire un titolo valido (da 1 a 50 caratteri).\n"));
                   continue;
                }

                write(clientFd, "Inserisci lo stato del ticket (Aperto, In corso, Chiuso) > ", strlen("Inserisci lo stato del ticket (Aperto, In corso, Chiuso) > "));
                n = read(clientFd, ticketTmp.Stato, sizeof(ticketTmp.Stato)-1);
                if (n <= 0) return -1;
                if (n == sizeof(ticketTmp.Stato)-1 && strchr(ticketTmp.Stato, '\n') == NULL) {
                    write(clientFd, "Input troppo lungo.\n", strlen("Input troppo lungo.\n"));
                    char readAll[100];
                    while (read(clientFd, readAll, sizeof(readAll)) > 0 && strchr(readAll, '\n') == NULL);
                    continue;
                }
                ticketTmp.Stato[n] = '\0';
                removeNewline(ticketTmp.Stato);   
                if (strcmp(ticketTmp.Stato, "Aperto") == 0 || strcmp(ticketTmp.Stato, "Chiuso") == 0 || strcmp(ticketTmp.Stato, "In corso") == 0) {
                    modifyStatus(clientFd, ticketTmp.Proprietario, ticketTmp.Titolo, ticketTmp.Stato);
                }
                 else {
                    write(clientFd, "\nStato errato, inserire un valore tra Aperto, In corso, Chiuso.\nTornerai al menu iniziale.\n",
                    strlen("\nPStato errato, inserire un valore tra Aperto, In corso, Chiuso.\nTornerai al menu iniziale.\n"));
                    continue;                                        
                 }

                break;        
    
            case 5:
                write(clientFd, "Disconnessione in corso...\n", strlen("Disconnessione in corso...\n"));
                sleep(1);
                return -1;      
                
            default:
                write(clientFd, "\nScelta non valida, riprovare.\n", strlen("\nScelta non valida, riprovare.\n"));
            
        }
    }
}

void serverShutdown (int sig) {
    for (int i = 0; i < connectedClients; i++) {
        close(clientFds[i]);
        kill(clientPid[i], SIGTERM);
    }
    close(serverFD);
    exit(0);
}


int main() {

    signal(SIGINT, serverShutdown);
    signal(SIGTERM, serverShutdown);
    system("clear");
    
    printf("Accensione del Server in corso.\n");

    serverFD = socket(AF_INET, SOCK_STREAM, DEFAULT_PROTOCOL);
    if (serverFD < 0) {
        perror("Errore nella creazione della socket\n");
        exit(EXIT_FAILURE);
    }
    
    serverSockAddrPtr = (struct sockaddr*) &serverINETAddress;
    serverLen = sizeof(serverINETAddress);
    serverINETAddress.sin_family = AF_INET;
    serverINETAddress.sin_port = htons(PORT);
    serverINETAddress.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    signal(SIGCHLD, SIG_IGN);
   
    if (bind(serverFD, serverSockAddrPtr, serverLen) < 0) {
        perror("Si è verificato un errore\n");
        exit(EXIT_FAILURE);
    }

    if (listen(serverFD, MAX_LOGIN) < 0) {
        perror("Si è verificato un errore\n");
        exit(EXIT_FAILURE);
    }

    printf("Server attivo.\n");
    
    struct sockaddr_in clientINETAddress;
    struct sockaddr* clientSockAddrPtr;
    clientSockAddrPtr = (struct sockaddr*) &clientINETAddress;
    socklen_t clientLen = sizeof(clientINETAddress);

    while (1) {
       
        int clientFd = accept(serverFD, clientSockAddrPtr, &clientLen);
        if (clientFd < 0) continue;
        if (connectedClients < MAX_LOGIN) {
            clientFds[connectedClients] = clientFd;
            printf("Un nuovo client ha eseguito l'accesso.\n");
        }
        else {
            dprintf(clientFd, "Server al momento non disponibile. Riprova più tardi.\n");
            close(clientFd);
            continue;
        }
        
        pid_t pid = fork();

        if (pid < 0) {
            close(clientFd);
            continue;
        }    
        
        else if (pid == 0) { 
        
            char username[USERNAME_LEN] = {0};
            read(clientFd, &clientPid[connectedClients++], sizeof(int));
            int typeOfClient = clientAuthentication(clientFd, username);
        
            if (typeOfClient < 0) {
                dprintf(clientFd, "Autenticazione fallita. Verrà effettuata la disconnessione.\n");
                clientFds[connectedClients] = 0;
                clientPid[connectedClients--] = 0;
                printf("Client disconnesso.\n");
                close(clientFd);
                exit(EXIT_FAILURE);
            }
            
            while (1) {
                if (typeOfClient) {
                    if (manageAgent(clientFd) == -1) break;
                } 
                else {
                    if (manageUser(clientFd, username) == -1) break;
                }
            }
            
            clientFds[connectedClients] = 0;
            clientPid[connectedClients--] = 0;
            printf("Client disconnesso.\n");
            close(clientFd);
            exit(EXIT_SUCCESS);
        }
        else close(clientFd);
    }
    
    close(serverFD);
    return 0;
}


