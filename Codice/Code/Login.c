#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include "Login.h"

int clientAuthentication(int clientFd, char usernameLog[USERNAME_LEN]) {

    int typeOfClient = -1;
    char buffer[256];
    snprintf(buffer, sizeof(buffer), "\nEffettuare il login per proseguire.\nDigitare:\n1) se sei un utente base\n2) se sei un agente\no qualsiasi altro tasto per uscire\n>");
    
    if (write(clientFd, buffer, strlen(buffer)) == -1) return -1;
    memset(buffer, 0, sizeof(buffer));
    ssize_t n = read(clientFd, buffer, sizeof(buffer) - 1);
    if (n <= 0) return -1;
    buffer[n] = '\0';
    typeOfClient = atoi(buffer);
    
    if (typeOfClient == 1) return authenticate(clientFd, "Login/Utenti.txt", "utente", typeOfClient-1, usernameLog);
    else if (typeOfClient == 2) return authenticate(clientFd, "Login/Agenti.txt", "agente", typeOfClient-1, usernameLog);
    else {
        write(clientFd, "Scelta non valida.\n", strlen("\nScelta non valida.\n") -1);
        return -1;
    }
}


int authenticate(int clientFd, const char *filePath, const char *prompt, int typeOfClient, char usernameLog[USERNAME_LEN]) {

    char username[USERNAME_LEN] = {0};
    char password[PASSWORD_LEN] = {0};
    char loginBuffer[128];
    
    snprintf(loginBuffer, sizeof(loginBuffer), "Inserisci username %s (da 1 a 30 caratteri) > ", prompt);
    if (write(clientFd, loginBuffer, strlen(loginBuffer)) == -1) return -1;
    ssize_t n = read(clientFd, username, USERNAME_LEN);
    if (n <= 0) return -1;
    username[n] = '\0';
    removeNewline(username);

    snprintf(loginBuffer, sizeof(loginBuffer), "Inserisci password %s (da 1 a 30 caratteri) > ", prompt);
    if (write(clientFd, loginBuffer, strlen(loginBuffer)) == -1) return -1;
    n = read(clientFd, password, PASSWORD_LEN);
    if (n <= 0) return -1;
    password[n] = '\0';
    removeNewline(password);

    FILE *loginFP = fopen(filePath, "r");
    if (!loginFP) {
        perror("Errore apertura file");
        return -1;
    }

    char usersameTemp[USERNAME_LEN], passwordTemp[PASSWORD_LEN];
    while (fscanf(loginFP, "%s %s", usersameTemp, passwordTemp) == 2) {
        if (strcmp(usersameTemp, username) == 0 && strcmp(passwordTemp, password) == 0) {
            fclose(loginFP);
            strcpy(usernameLog, username);
            return typeOfClient;
        }
    }

    fclose(loginFP);
    return -1;
}

void removeNewline(char *str) {
    if (str == NULL) return;
    size_t len = strlen(str);
    if (len == 0) return;
    if (str[len - 1] == '\n') {
        str[len - 1] = 0;
    }
}



