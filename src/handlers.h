#ifndef HANDLERS_H
#define HANDLERS_H

#include "server.h"

void handle_ping(const Request *req, int client_fd);
void handle_status(const Request *req, int client_fd);
void handle_notes_get(const Request *req, int client_fd);
void handle_notes_post(const Request *req, int client_fd);
void handle_notes_delete(const Request *req, int client_fd);
void handle_telegram(const Request *req, int client_fd);
void handle_logs(const Request *req, int client_fd);
void handle_not_found(const Request *req, int client_fd);
void handle_options(const Request *req, int client_fd);

#endif
