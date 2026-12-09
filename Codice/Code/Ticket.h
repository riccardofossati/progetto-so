#ifndef TICKET_H
#define TICKET_H

#include <stdlib.h>
#include <time.h>
#include "Login.h"
#include "Server.h"
#include "cJSON.h"

#define JSON_FILE "Ticketing.json"
#define TITLE_LEN 50
#define DESC_LEN 100

typedef struct {
    char Proprietario[USERNAME_LEN];
    char Titolo[TITLE_LEN];
    char Descrizione[DESC_LEN];
    char DataCreazione[20];
    char Priorita[10];
    char Stato[10];
    char Agente[USERNAME_LEN];
} Ticket;

cJSON* openJson(char **buffer);
int updateJson(cJSON *root, char *buffer);
void setTodayDate(char *creationDate);
void printTicket(int clientFd, cJSON *ticket, int index);
void showAllUserTickets(int clientFd, char username[USERNAME_LEN]);
void searchTicketByField(int clientFd, char username[USERNAME_LEN], const char *field, const char *value);
int addTicket(int clientFd, Ticket *ticket);
void showAllTickets(int clientFd);
int modifyAssignedAgent(int clientFd, const char *owner, const char *title, const char *agent);
void modifyPriority(int clientFd, const char *owner, const char *title, const char *priority);
void modifyStatus(int clientFd, const char *owner, const char *title, const char *status);

#endif
