#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include "Ticket.h"


cJSON* openJson(char **buffer) {

    FILE *f = fopen(JSON_FILE, "r");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    int length = ftell(f);
    fseek(f, 0, SEEK_SET);
    *buffer = malloc(length + 1);
    fread(*buffer, 1, length, f);
    (*buffer)[length] = '\0';
    fclose(f);
    
    return cJSON_Parse(*buffer);
}

void setTodayDate(char *creationDate) {

    time_t todayDate = time(NULL);
    struct tm *t = localtime(&todayDate);
    strftime(creationDate, 11, "%d/%m/%Y", t);   
}


int updateJson(cJSON *root, char *buffer) {

    char *updatedJson = cJSON_Print(root);
    
    if (!updatedJson) {
        cJSON_Delete(root);
        free(buffer);
        return 0;
    }
    
    FILE *f = fopen(JSON_FILE, "w");
    if (!f) {
        free(updatedJson);
        cJSON_Delete(root);
        free(buffer);
        return 0;
    }
    
    fwrite(updatedJson, 1, strlen(updatedJson), f);
    fclose(f);
    free(updatedJson);
    cJSON_Delete(root);
    free(buffer);
    return 1;
}

void printTicket(int clientFd, cJSON *ticket, int index) {
   
    char buffer[MSG_LEN];
    
    cJSON *ticketOwner = cJSON_GetObjectItem(ticket, "Proprietario");
    cJSON *ticketTitle = cJSON_GetObjectItem(ticket, "Titolo");
    cJSON *ticketInfo = cJSON_GetObjectItem(ticket, "Descrizione");
    cJSON *ticketCreationDate = cJSON_GetObjectItem(ticket, "Data creazione");
    cJSON *ticketPriority = cJSON_GetObjectItem(ticket, "Priorità");
    cJSON *ticketStatus = cJSON_GetObjectItem(ticket, "Stato");
    cJSON *ticketAgent = cJSON_GetObjectItem(ticket, "Agente assegnato");

    snprintf(buffer, sizeof(buffer),
        "\n--- Ticket %d ---\n"
        "Proprietario: %s\n"
        "Titolo: %s\n"
        "Descrizione: %s\n"
        "Data creazione: %s\n"
        "Priorità: %s\n"
        "Stato: %s\n"
        "Agente assegnato: %s\n",
        index,
        ticketOwner ? ticketOwner->valuestring : "",
        ticketTitle ? ticketTitle->valuestring : "",
        ticketInfo ? ticketInfo->valuestring : "",
        ticketCreationDate ? ticketCreationDate->valuestring : "",
        ticketPriority ? ticketPriority->valuestring : "Bassa",
        ticketStatus ? ticketStatus->valuestring : "Aperto",
        ticketAgent ? ticketAgent->valuestring : "Non assegnato");

    write(clientFd, buffer, strlen(buffer));
}

void showAllUserTickets(int clientFd, char username[USERNAME_LEN]) {
   
    int count = 0;
    char *buffer;
    cJSON *root = openJson(&buffer);
    
    if (!root) {
        write(clientFd, "Errore nell'apertura del file JSON.\n", strlen("Errore nell'apertura del file JSON.\n"));
        free(buffer);
        return;
    }

    cJSON *ticketsArray = cJSON_GetObjectItem(root, "tickets");
    
    for (int i = 0; i < cJSON_GetArraySize(ticketsArray); i++) {
        cJSON *ticket = cJSON_GetArrayItem(ticketsArray, i);
        cJSON *ticketOwner = cJSON_GetObjectItem(ticket, "Proprietario");

        if (cJSON_IsString(ticketOwner) && strcmp(ticketOwner->valuestring, username) == 0) {
            printTicket(clientFd, ticket, ++count);
        }
    }

    if (count == 0) {
        write(clientFd, "Al momento non risultano ticket a suo nome.\n", strlen("Al momento non risultano ticket a suo nome.\n"));
    }

    cJSON_Delete(root);
    free(buffer);
    
}


void searchTicketByField(int clientFd, char username[USERNAME_LEN], const char *field, const char *value) {
       
    int count = 0;
    char *buffer;
    cJSON *root = openJson(&buffer);
    
    if (!root) {
        write(clientFd, "Errore nell'apertura del file JSON.\n", strlen("Errore nell'apertura del file JSON.\n"));
        free(buffer);
        return;
    }

    cJSON *ticketsArray = cJSON_GetObjectItem(root, "tickets");   
   
    for (int i = 0; i < cJSON_GetArraySize(ticketsArray); i++) {
        cJSON *ticket = cJSON_GetArrayItem(ticketsArray, i);
        cJSON *ticketOwner = cJSON_GetObjectItem(ticket, "Proprietario");
        cJSON *ticketField = cJSON_GetObjectItem(ticket, field);
        
        if (cJSON_IsString(ticketOwner) && cJSON_IsString(ticketField) && strcmp(ticketOwner->valuestring, username) == 0 && strcmp(ticketField->valuestring, value) == 0) {
            printTicket(clientFd, ticket, ++count);
        }
    }
    
    if (count == 0) {
        char exitMsg[MSG_LEN];
        snprintf(exitMsg, sizeof(exitMsg), "\nAl momento non risultano ticket della categoria '%s' con valore '%s'\n", field, value);
        write(clientFd, exitMsg, strlen(exitMsg));
    }

    cJSON_Delete(root);
    free(buffer);

}


int addTicket(int clientFd, Ticket *ticket) {

    int updated = 0;
    char *buffer;
    cJSON *root = openJson(&buffer);
    
    if (!root) {
        write(clientFd, "Errore nell'apertura del file JSON.\n", strlen("Errore nell'apertura del file JSON.\n"));
        free(buffer);
        return 0;
    }

    cJSON *ticketsArray = cJSON_GetObjectItem(root, "tickets");  
    setTodayDate(ticket->DataCreazione);

    cJSON *newTicket = cJSON_CreateObject();
    cJSON_AddStringToObject(newTicket, "Proprietario", ticket->Proprietario);
    cJSON_AddStringToObject(newTicket, "Titolo", ticket->Titolo);
    cJSON_AddStringToObject(newTicket, "Descrizione", ticket->Descrizione);
    cJSON_AddStringToObject(newTicket, "Data creazione", ticket->DataCreazione);
    cJSON_AddStringToObject(newTicket, "Priorità", ticket->Priorita);
    cJSON_AddStringToObject(newTicket, "Stato", ticket->Stato);
    cJSON_AddStringToObject(newTicket, "Agente assegnato", ticket->Agente);

    cJSON_AddItemToArray(ticketsArray, newTicket);

    updated = updateJson(root, buffer);
    
    if (updated == 1) {
        write(clientFd, "\nTicket inserito\n", strlen("\nTicket inserito\n"));
        return 1;
    }
    else {
        write(clientFd, "Errore nell'apertura del file JSON.\n", strlen("Errore nell'apertura del file JSON.\n"));
        return 0;
    }
    
}


void showAllTickets(int clientFd) {
       
    int count = 0;
    char *buffer;
    cJSON *root = openJson(&buffer);
    
    if (!root) {
        write(clientFd, "Errore nell'apertura del file JSON.\n", strlen("Errore nell'apertura del file JSON.\n"));
        free(buffer);
        return;
    }

    cJSON *ticketsArray = cJSON_GetObjectItem(root, "tickets");
    
    for (int i = 0; i < cJSON_GetArraySize(ticketsArray); i++) {
        cJSON *ticket = cJSON_GetArrayItem(ticketsArray, i);
        printTicket(clientFd, ticket, ++count);
    }

    if (count == 0) {
        write(clientFd, "Nessun ticket presente.\n", strlen("Nessun ticket presente.\n"));
    }

    cJSON_Delete(root);
    free(buffer);

}


int modifyAssignedAgent(int clientFd, const char* owner, const char *title, const char *agent) {
       
    int updated, count = 0;
    char *buffer;
    cJSON *root = openJson(&buffer);
    
    if (!root) {
        write(clientFd, "Errore nell'apertura del file JSON.\n", strlen("Errore nell'apertura del file JSON.\n"));
        free(buffer);
        return 0;
    }

    cJSON *ticketsArray = cJSON_GetObjectItem(root, "tickets");
       
    for (int i = 0; i < cJSON_GetArraySize(ticketsArray); i++) {
        cJSON *ticket = cJSON_GetArrayItem(ticketsArray, i);
        cJSON *ticketOwner = cJSON_GetObjectItem(ticket, "Proprietario");
        cJSON *ticketTitle = cJSON_GetObjectItem(ticket, "Titolo");
        
        if (cJSON_IsString(ticketOwner) && cJSON_IsString(ticketTitle) && strcmp(ticketOwner->valuestring, owner) == 0 && strcmp(ticketTitle->valuestring, title) == 0) {
            cJSON_ReplaceItemInObjectCaseSensitive(ticket, "Agente assegnato", cJSON_CreateString(agent));
            count++;
        }
    }
    
    if (count == 0) {
        char exitMsg[MSG_LEN];
        snprintf(exitMsg, sizeof(exitMsg), "\nAl momento non risultano ticket di '%s' con titolo '%s'\n", owner, title);
        write(clientFd, exitMsg, strlen(exitMsg));
        return 0;
    }
    
    if (count > 0) {
        updated = updateJson(root, buffer);
        if (updated == 1) {
            write(clientFd, "\nModifica fatta\n", strlen("\nModifica fatta\n"));
            return 1;
        }
        else {
            write(clientFd, "Errore nell'apertura del file JSON.\n", strlen("Errore nell'apertura del file JSON.\n"));
            return 0;
        }
    }
    
}


void modifyPriority(int clientFd, const char* owner, const char *title, const char *priority) {
       
    int updated, count = 0;
    char *buffer;
    cJSON *root = openJson(&buffer);
    
    if (!root) {
        write(clientFd, "Errore nell'apertura del file JSON.\n", strlen("Errore nell'apertura del file JSON.\n"));
        free(buffer);
        return;
    }

    cJSON *ticketsArray = cJSON_GetObjectItem(root, "tickets");
    char printTicket[MSG_LEN];
       
    for (int i = 0; i < cJSON_GetArraySize(ticketsArray); i++) {
        cJSON *ticket = cJSON_GetArrayItem(ticketsArray, i);
        cJSON *ticketOwner = cJSON_GetObjectItem(ticket, "Proprietario");
        cJSON *ticketTitle = cJSON_GetObjectItem(ticket, "Titolo");
        
        if (cJSON_IsString(ticketOwner) && cJSON_IsString(ticketTitle) && strcmp(ticketOwner->valuestring, owner) == 0 && strcmp(ticketTitle->valuestring, title) == 0) {
            cJSON_ReplaceItemInObjectCaseSensitive(ticket, "Priorità", cJSON_CreateString(priority));
            count++;
        }
    }
    
    if (count == 0) {
        char exitMsg[MSG_LEN];
        snprintf(exitMsg, sizeof(exitMsg), "\nAl momento non risultano ticket di '%s' con titolo '%s'\n", owner, title);
        write(clientFd, exitMsg, strlen(exitMsg));
        return;
    }
    
    if (count > 0) {
        updated = updateJson(root, buffer);
        if (updated == 1) {
            write(clientFd, "\nModifica fatta\n", strlen("\nModifica fatta\n"));
        }
        else {
            write(clientFd, "Errore nell'apertura del file JSON.\n", strlen("Errore nell'apertura del file JSON.\n"));
        }
    }

}

void modifyStatus(int clientFd, const char* owner, const char *title, const char *status) {
       
    int updated, count = 0;
    char *buffer;
    cJSON *root = openJson(&buffer);
    
    if (!root) {
        write(clientFd, "Errore nell'apertura del file JSON.\n", strlen("Errore nell'apertura del file JSON.\n"));
        free(buffer);
        return;
    }

    cJSON *ticketsArray = cJSON_GetObjectItem(root, "tickets");
    char printTicket[MSG_LEN];
       
    for (int i = 0; i < cJSON_GetArraySize(ticketsArray); i++) {
        cJSON *ticket = cJSON_GetArrayItem(ticketsArray, i);
        cJSON *ticketOwner = cJSON_GetObjectItem(ticket, "Proprietario");
        cJSON *ticketTitle = cJSON_GetObjectItem(ticket, "Titolo");
        
        if (cJSON_IsString(ticketOwner) && cJSON_IsString(ticketTitle) && strcmp(ticketOwner->valuestring, owner) == 0 && strcmp(ticketTitle->valuestring, title) == 0) {
            cJSON_ReplaceItemInObjectCaseSensitive(ticket, "Stato", cJSON_CreateString(status));
            count++;
        }
    }
    
    if (count == 0) {
        char exitMsg[MSG_LEN];
        snprintf(exitMsg, sizeof(exitMsg), "\nAl momento non risultano ticket di '%s' con titolo '%s'\n", owner, title);
        write(clientFd, exitMsg, strlen(exitMsg));
        return;
    }
    
    if (count > 0) {
        updated = updateJson(root, buffer);
        if (updated == 1) {
            write(clientFd, "\nModifica fatta\n", strlen("\nModifica fatta\n"));
        }
        else {
            write(clientFd, "Errore nell'apertura del file JSON.\n", strlen("Errore nell'apertura del file JSON.\n"));
        }
    }

}
