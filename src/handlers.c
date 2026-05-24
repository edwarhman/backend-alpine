#include "handlers.h"
#include "server.h"
#include "json.h"
#include "storage.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static void json_array_append(JsonBuf *j, const char *val) {
    if (j->len > 1 && j->buf[j->len - 1] != '[') {
        if (j->len < j->cap - 1) {
            j->buf[j->len++] = ',';
        }
    }
    char buf[4096];
    snprintf(buf, sizeof(buf), "\"%s\"", val);
    size_t l = strlen(buf);
    if (j->len + l < j->cap - 1) {
        memcpy(j->buf + j->len, buf, l);
        j->len += l;
        j->buf[j->len] = '\0';
    }
}

void handle_ping(const Request *req, int client_fd) {
    (void)req;
    send_json(client_fd, 200, "{\"ok\":true}");
}

void handle_status(const Request *req, int client_fd) {
    (void)req;
    char buf[4096];
    JsonBuf j;
    json_init(&j, buf, sizeof(buf));
    json_object(&j);

    char uptime[256] = "?";
    char mem[256] = "?";
    char cpu[256] = "?";
    char disk[256] = "?";
    char load[256] = "?";
    char procs[256] = "?";

    FILE *fp;

    fp = popen("cat /proc/uptime 2>/dev/null | awk '{print int($1/60)\"min\"}'", "r");
    if (fp && fgets(uptime, sizeof(uptime), fp)) { char *nl = strchr(uptime, '\n'); if (nl) *nl = '\0'; }
    if (fp) pclose(fp);

    fp = popen("free -m 2>/dev/null | grep Mem | awk '{print $3\"/\"$2\"MB\"}'", "r");
    if (fp && fgets(mem, sizeof(mem), fp)) { char *nl = strchr(mem, '\n'); if (nl) *nl = '\0'; }
    if (fp) pclose(fp);

    fp = popen("cat /proc/loadavg 2>/dev/null | awk '{print $1\", \"$2\", \"$3}'", "r");
    if (fp && fgets(load, sizeof(load), fp)) { char *nl = strchr(load, '\n'); if (nl) *nl = '\0'; }
    if (fp) pclose(fp);

    fp = popen("df -h / 2>/dev/null | tail -1 | awk '{print $3\"/\"$2\" (\"$5\")\"}'", "r");
    if (fp && fgets(disk, sizeof(disk), fp)) { char *nl = strchr(disk, '\n'); if (nl) *nl = '\0'; }
    if (fp) pclose(fp);

    fp = popen("cat /proc/cpuinfo 2>/dev/null | grep 'model name' | head -1 | cut -d: -f2 | sed 's/^ //'", "r");
    if (fp && fgets(cpu, sizeof(cpu), fp)) { char *nl = strchr(cpu, '\n'); if (nl) *nl = '\0'; }
    if (fp) pclose(fp);

    fp = popen("ps 2>/dev/null | wc -l", "r");
    if (fp && fgets(procs, sizeof(procs), fp)) { char *nl = strchr(procs, '\n'); if (nl) *nl = '\0'; }
    if (fp) pclose(fp);

    json_string(&j, "uptime", uptime); json_comma(&j);
    json_string(&j, "memory", mem); json_comma(&j);
    json_string(&j, "cpu", cpu); json_comma(&j);
    json_string(&j, "disk", disk); json_comma(&j);
    json_string(&j, "load", load); json_comma(&j);
    json_string(&j, "processes", procs);

    json_object_end(&j);
    send_json(client_fd, 200, json_str(&j));
}

void handle_notes_get(const Request *req, int client_fd) {
    (void)req;
    NoteList *list = notes_load();
    if (!list) {
        send_error(client_fd, 500, "failed to load notes");
        return;
    }

    char buf[65536];
    JsonBuf j;
    json_init(&j, buf, sizeof(buf));
    json_array(&j);

    for (int i = 0; i < list->count; i++) {
        if (i > 0) json_comma(&j);
        json_object(&j);
        json_int(&j, "id", list->notes[i].id); json_comma(&j);
        json_string(&j, "title", list->notes[i].title); json_comma(&j);
        json_string(&j, "body", list->notes[i].body);
        json_object_end(&j);
    }

    json_array_end(&j);
    notes_free(list);
    send_json(client_fd, 200, json_str(&j));
}

static void extract_string(const char *body, const char *key, char *out, size_t out_size) {
    out[0] = '\0';
    char *p = strstr(body, key);
    if (!p) return;
    p = strchr(p, ':');
    if (!p) return;
    p = strchr(p, '"');
    if (!p) return;
    p++;
    int i = 0;
    while (*p && *p != '"' && i < (int)out_size - 1)
        out[i++] = *p++;
    out[i] = '\0';
}

void handle_notes_post(const Request *req, int client_fd) {
    NoteList *list = notes_load();
    if (!list) {
        send_error(client_fd, 500, "failed to load notes");
        return;
    }

    char title[256] = "";
    char body[2048] = "";
    extract_string(req->body, "\"title\"", title, sizeof(title));
    extract_string(req->body, "\"body\"", body, sizeof(body));

    if (title[0] == '\0') {
        notes_free(list);
        send_error(client_fd, 400, "title is required");
        return;
    }

    int id = notes_add(list, title, body);
    if (id < 0) {
        notes_free(list);
        send_error(client_fd, 500, "failed to add note");
        return;
    }

    notes_save(list);
    notes_free(list);

    char resp[5120];
    snprintf(resp, sizeof(resp), "{\"id\":%d,\"title\":\"%s\",\"body\":\"%.4000s\"}", id, title, body);
    send_json(client_fd, 201, resp);
}

void handle_notes_delete(const Request *req, int client_fd) {
    const char *p = req->path;
    const char *last_slash = NULL;
    while (*p) { if (*p == '/') last_slash = p; p++; }
    int id = last_slash ? atoi(last_slash + 1) : 0;

    if (id <= 0) {
        send_error(client_fd, 400, "invalid note id");
        return;
    }

    NoteList *list = notes_load();
    if (!list) {
        send_error(client_fd, 500, "failed to load notes");
        return;
    }

    if (notes_delete(list, id) < 0) {
        notes_free(list);
        send_error(client_fd, 404, "note not found");
        return;
    }

    notes_save(list);
    notes_free(list);
    send_json(client_fd, 200, "{\"ok\":true}");
}

void handle_telegram(const Request *req, int client_fd) {
    char text[2048] = "";
    extract_string(req->body, "\"text\"", text, sizeof(text));

    if (text[0] == '\0') {
        send_error(client_fd, 400, "text is required");
        return;
    }

    char cmd[4096];
    snprintf(cmd, sizeof(cmd), "sh scripts/telegram.sh '%s' 2>/dev/null", text);

    char result[1024] = "";
    FILE *fp = popen(cmd, "r");
    if (fp) {
        if (!fgets(result, sizeof(result), fp))
            snprintf(result, sizeof(result), "sent");
        pclose(fp);
    }

    char resp[2048];
    snprintf(resp, sizeof(resp), "{\"ok\":true,\"result\":\"%s\"}", result);
    send_json(client_fd, 200, resp);
}

void handle_logs(const Request *req, int client_fd) {
    (void)req;
    char buf[65536];
    JsonBuf j;
    json_init(&j, buf, sizeof(buf));
    json_array(&j);

    FILE *fp = popen("tail -50 /var/log/messages 2>/dev/null || tail -50 /var/log/syslog 2>/dev/null || echo 'no logs available'", "r");
    if (fp) {
        char line[512];
        while (fgets(line, sizeof(line), fp)) {
            char *nl = strchr(line, '\n');
            if (nl) *nl = '\0';
            json_array_append(&j, line);
        }
        pclose(fp);
    }

    json_array_end(&j);
    send_json(client_fd, 200, json_str(&j));
}

void handle_not_found(const Request *req, int client_fd) {
    (void)req;
    send_error(client_fd, 404, "not found");
}

void handle_options(const Request *req, int client_fd) {
    (void)req;
    send_json(client_fd, 200, "{\"ok\":true}");
}
