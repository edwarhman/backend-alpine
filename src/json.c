#include "json.h"
#include <string.h>
#include <stdio.h>

void json_init(JsonBuf *j, char *buf, size_t cap) {
    j->buf = buf;
    j->cap = cap;
    j->len = 0;
    j->buf[0] = '\0';
}

static void append(JsonBuf *j, const char *s) {
    while (*s && j->len < j->cap - 1) {
        j->buf[j->len++] = *s++;
    }
    j->buf[j->len] = '\0';
}

void json_object(JsonBuf *j)  { append(j, "{"); }
void json_object_end(JsonBuf *j) { append(j, "}"); }
void json_array(JsonBuf *j)   { append(j, "["); }
void json_array_end(JsonBuf *j)  { append(j, "]"); }
void json_comma(JsonBuf *j)   { append(j, ","); }

void json_string(JsonBuf *j, const char *key, const char *val) {
    char tmp[4096];
    snprintf(tmp, sizeof(tmp), "\"%s\":\"%s\"", key, val);
    append(j, tmp);
}

void json_int(JsonBuf *j, const char *key, int val) {
    char tmp[128];
    snprintf(tmp, sizeof(tmp), "\"%s\":%d", key, val);
    append(j, tmp);
}

void json_float(JsonBuf *j, const char *key, double val, int prec) {
    char tmp[128];
    snprintf(tmp, sizeof(tmp), "\"%s\":%.*f", key, prec, val);
    append(j, tmp);
}

void json_bool(JsonBuf *j, const char *key, int val) {
    char tmp[128];
    snprintf(tmp, sizeof(tmp), "\"%s\":%s", key, val ? "true" : "false");
    append(j, tmp);
}

void json_raw(JsonBuf *j, const char *key, const char *val) {
    char tmp[4096];
    snprintf(tmp, sizeof(tmp), "\"%s\":%s", key, val);
    append(j, tmp);
}

const char *json_str(JsonBuf *j) {
    return j->buf;
}
