#ifndef SERVER_H
#define SERVER_H

#include <stddef.h>

#define MAX_PATH 1024
#define MAX_BODY 65536

typedef struct {
    char method[16];
    char path[MAX_PATH];
    char body[MAX_BODY];
    size_t body_len;
} Request;

int server_listen(int port);
void server_run(int server_fd);
void send_json(int fd, int status, const char *json);
void send_error(int fd, int status, const char *msg);

#endif
