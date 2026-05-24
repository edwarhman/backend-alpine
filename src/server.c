#include "server.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

void handle_request(const Request *req, int client_fd);

#define MAX_CLIENTS 64
#define READ_BUF 8192

static int parse_request(int fd, Request *req) {
    char buf[READ_BUF];
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    if (n <= 0) return -1;
    buf[n] = '\0';

    memset(req, 0, sizeof(*req));

    // Parse: "METHOD /path HTTP/1.1\r\n..."
    char *p = buf;
    int i = 0;

    // method
    while (*p && *p != ' ' && i < (int)sizeof(req->method) - 1)
        req->method[i++] = *p++;
    req->method[i] = '\0';
    if (*p == ' ') p++;
    while (*p == ' ') p++;

    // path
    i = 0;
    while (*p && *p != ' ' && *p != '\r' && *p != '\n' && *p != '?' && i < (int)sizeof(req->path) - 1)
        req->path[i++] = *p++;
    req->path[i] = '\0';

    // body after \r\n\r\n
    char *body_start = strstr(buf, "\r\n\r\n");
    if (body_start) {
        body_start += 4;
        req->body_len = (size_t)(buf + n - body_start);
        if (req->body_len > sizeof(req->body) - 1)
            req->body_len = sizeof(req->body) - 1;
        memcpy(req->body, body_start, req->body_len);
        req->body[req->body_len] = '\0';
    }

    return 0;
}

static void send_response(int fd, int status, const char *status_text,
                          const char *content_type, const char *body) {
    char resp[65536];
    int n = snprintf(resp, sizeof(resp),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, DELETE, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        status, status_text,
        content_type,
        strlen(body),
        body);
    write(fd, resp, (size_t)n);
    shutdown(fd, SHUT_WR);
}

void send_json(int fd, int status, const char *json) {
    send_response(fd, status, status == 200 ? "OK" : status == 201 ? "Created" : status == 404 ? "Not Found" : "Bad Request", "application/json", json);
}

void send_error(int fd, int status, const char *msg) {
    char json[512];
    snprintf(json, sizeof(json), "{\"error\":\"%s\"}", msg);
    send_json(fd, status, json);
}

int server_listen(int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return -1;
    }

    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((unsigned short)port);

    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(fd);
        return -1;
    }

    if (listen(fd, 10) < 0) {
        perror("listen");
        close(fd);
        return -1;
    }

    return fd;
}

void server_run(int server_fd) {
    struct pollfd fds[MAX_CLIENTS + 1];
    int client_fds[MAX_CLIENTS];
    int nfds = 1;

    for (int i = 0; i < MAX_CLIENTS; i++) client_fds[i] = -1;

    fds[0].fd = server_fd;
    fds[0].events = POLLIN;

    printf("Listening on http://0.0.0.0:8080\n");

    while (1) {
        int ret = poll(fds, (nfds_t)nfds, -1);
        if (ret < 0) {
            perror("poll");
            break;
        }

        if (fds[0].revents & POLLIN) {
            struct sockaddr_in client_addr;
            socklen_t addrlen = sizeof(client_addr);
            int client = accept(server_fd, (struct sockaddr*)&client_addr, &addrlen);
            if (client >= 0 && nfds <= MAX_CLIENTS) {
                fds[nfds].fd = client;
                fds[nfds].events = POLLIN;
                client_fds[nfds - 1] = client;
                nfds++;
            } else if (client >= 0) {
                close(client);
            }
        }

        for (int i = 1; i < nfds; i++) {
            if (fds[i].revents & (POLLIN | POLLHUP | POLLERR)) {
                int client = fds[i].fd;
                Request req;
                if (parse_request(client, &req) < 0) {
                    close(client);
                    fds[i] = fds[nfds - 1];
                    client_fds[i - 1] = client_fds[nfds - 2];
                    nfds--;
                    i--;
                    continue;
                }

                handle_request(&req, client);
                close(client);

                fds[i] = fds[nfds - 1];
                client_fds[i - 1] = client_fds[nfds - 2];
                nfds--;
                i--;
            }
        }
    }
}
