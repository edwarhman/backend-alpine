#include "server.h"
#include "handlers.h"
#include <string.h>
#include <stdio.h>
#include <unistd.h>

typedef struct {
    const char *method;
    const char *path;
    void (*handler)(const Request *req, int client_fd);
} Route;

static Route routes[] = {
    {"GET",    "/api/ping",           handle_ping},
    {"GET",    "/api/status",         handle_status},
    {"GET",    "/api/notes",          handle_notes_get},
    {"POST",   "/api/notes",          handle_notes_post},
    {"DELETE", "/api/notes",          handle_notes_delete},
    {"POST",   "/api/telegram",       handle_telegram},
    {"GET",    "/api/logs",           handle_logs},
    {"OPTIONS", "*",                  handle_options},
    {NULL, NULL, NULL},
};

static int path_matches(const char *route_path, const char *req_path) {
    // Exact match or prefix match for /api/notes/*
    if (strcmp(route_path, req_path) == 0) return 1;

    // Handle /api/notes/{id} -> /api/notes
    size_t rlen = strlen(route_path);
    if (strncmp(route_path, req_path, rlen) == 0 && req_path[rlen] == '/')
        return 1;

    return 0;
}

void handle_request(const Request *req, int client_fd) {
    for (int i = 0; routes[i].method; i++) {
        if (strcmp(routes[i].method, req->method) != 0) continue;
        if (routes[i].path[0] == '*' || path_matches(routes[i].path, req->path)) {
            routes[i].handler(req, client_fd);
            return;
        }
    }
    handle_not_found(req, client_fd);
}

int main(void) {
    int fd = server_listen(8080);
    if (fd < 0) return 1;
    server_run(fd);
    close(fd);
    return 0;
}
