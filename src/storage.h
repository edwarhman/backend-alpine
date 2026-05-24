#ifndef STORAGE_H
#define STORAGE_H

typedef struct {
    int id;
    char title[256];
    char body[2048];
} Note;

typedef struct {
    Note *notes;
    int count;
    int cap;
} NoteList;

NoteList *notes_load(void);
int notes_save(NoteList *list);
void notes_free(NoteList *list);
int notes_add(NoteList *list, const char *title, const char *body);
int notes_delete(NoteList *list, int id);

#endif
