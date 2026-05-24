#ifndef JSON_H
#define JSON_H

#include <stddef.h>

typedef struct {
    char *buf;
    size_t cap;
    size_t len;
} JsonBuf;

void json_init(JsonBuf *j, char *buf, size_t cap);
void json_object(JsonBuf *j);
void json_object_end(JsonBuf *j);
void json_array(JsonBuf *j);
void json_array_end(JsonBuf *j);
void json_string(JsonBuf *j, const char *key, const char *val);
void json_int(JsonBuf *j, const char *key, int val);
void json_float(JsonBuf *j, const char *key, double val, int prec);
void json_bool(JsonBuf *j, const char *key, int val);
void json_comma(JsonBuf *j);
void json_raw(JsonBuf *j, const char *key, const char *val);
const char *json_str(JsonBuf *j);

#endif
