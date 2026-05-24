#include "storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NOTES_PATH "data/notes.json"
#define INITIAL_CAP 16

NoteList *notes_load(void) {
    NoteList *list = calloc(1, sizeof(NoteList));
    if (!list) return NULL;

    list->notes = calloc(INITIAL_CAP, sizeof(Note));
    if (!list->notes) {
        free(list);
        return NULL;
    }
    list->cap = INITIAL_CAP;
    list->count = 0;

    FILE *f = fopen(NOTES_PATH, "r");
    if (!f) return list;

    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    rewind(f);
    if (len <= 0) { fclose(f); return list; }

    char *buf = malloc((size_t)len + 1);
    if (!buf) { fclose(f); return list; }
    size_t r = fread(buf, 1, (size_t)len, f);
    buf[r] = '\0';
    fclose(f);

    // Minimal JSON parser: expects [{"id":N,"title":"...","body":"..."},...]
    char *p = buf;
    // skip to first {
    p = strchr(p, '{');
    while (p) {
        if (list->count >= list->cap) {
            list->cap *= 2;
            Note *tmp = realloc(list->notes, (size_t)list->cap * sizeof(Note));
            if (!tmp) break;
            list->notes = tmp;
        }

        Note *note = &list->notes[list->count];
        memset(note, 0, sizeof(Note));

        // parse id
        char *k = strstr(p, "\"id\"");
        if (k) {
            k = strchr(k, ':');
            if (k) note->id = atoi(k + 1);
        }
        // parse title
        k = strstr(p, "\"title\"");
        if (k) {
            k = strchr(k, ':');
            if (k) {
                k = strchr(k, '"');
                if (k) {
                    k++;
                    int i = 0;
                    while (*k && *k != '"' && i < (int)sizeof(note->title) - 1)
                        note->title[i++] = *k++;
                    note->title[i] = '\0';
                }
            }
        }
        // parse body
        k = strstr(p, "\"body\"");
        if (k) {
            k = strchr(k, ':');
            if (k) {
                k = strchr(k, '"');
                if (k) {
                    k++;
                    int i = 0;
                    while (*k && *k != '"' && i < (int)sizeof(note->body) - 1)
                        note->body[i++] = *k++;
                    note->body[i] = '\0';
                }
            }
        }

        list->count++;
        p = strchr(p + 1, '{');
    }

    free(buf);
    return list;
}

int notes_save(NoteList *list) {
    FILE *f = fopen(NOTES_PATH, "w");
    if (!f) return -1;

    fprintf(f, "[");
    for (int i = 0; i < list->count; i++) {
        if (i > 0) fprintf(f, ",");
        fprintf(f, "{\"id\":%d,\"title\":\"%s\",\"body\":\"%s\"}",
                list->notes[i].id, list->notes[i].title, list->notes[i].body);
    }
    fprintf(f, "]\n");
    fclose(f);
    return 0;
}

void notes_free(NoteList *list) {
    if (list) {
        free(list->notes);
        free(list);
    }
}

int notes_add(NoteList *list, const char *title, const char *body) {
    if (list->count >= list->cap) {
        list->cap *= 2;
        Note *tmp = realloc(list->notes, (size_t)list->cap * sizeof(Note));
        if (!tmp) return -1;
        list->notes = tmp;
    }

    int max_id = 0;
    for (int i = 0; i < list->count; i++)
        if (list->notes[i].id > max_id) max_id = list->notes[i].id;

    Note *note = &list->notes[list->count];
    note->id = max_id + 1;
    snprintf(note->title, sizeof(note->title), "%s", title);
    snprintf(note->body, sizeof(note->body), "%s", body);
    list->count++;
    return note->id;
}

int notes_delete(NoteList *list, int id) {
    for (int i = 0; i < list->count; i++) {
        if (list->notes[i].id == id) {
            list->notes[i] = list->notes[list->count - 1];
            list->count--;
            return 0;
        }
    }
    return -1;
}
