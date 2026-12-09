#ifndef LOGIN_H
#define LOGIN_H

#define MSG_LEN 2048
#define USERNAME_LEN 30
#define PASSWORD_LEN 30

int clientAuthentication(int clientFd, char usernameLog[USERNAME_LEN]);
int authenticate(int clientFd, const char *filePath, const char *prompt, int typeOfClient, char usernameLog[USERNAME_LEN]);
void removeNewline(char *str);


#endif
