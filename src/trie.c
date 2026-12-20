#include "trie.h"
#include <stdio.h>
#include <stdlib.h>

static int letter_index(char c) {
    /* единственное место, которое знает алфавит */
    if (c < 'a' || c > 'z')
        return -1;
    return c - 'a';
}

Trie *trie_new(void) {
    Trie *t = calloc(1, sizeof(Trie));
    if (t == NULL) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }
    return t;
}

int trie_set(Trie *t, const char *name, double value) {
    /* сначала проверяем имя целиком, потом прокладываем путь */
    if (name[0] == '\0')
        return 0;
    for (const char *p = name; *p; p++)
        if (letter_index(*p) < 0)
            return 0;
    for (const char *p = name; *p; p++) {
        int i = letter_index(*p);
        if (t->next[i] == NULL)
            t->next[i] = trie_new();
        t = t->next[i];
    }
    t->has_value = 1;
    t->value = value;
    return 1;
}

int trie_get(const Trie *t, const char *name, double *value) {
    /* 1, если имя нашлось, значение в *value */
    for (const char *p = name; *p && t != NULL; p++) {
        int i = letter_index(*p);
        if (i < 0)
            return 0;
        t = t->next[i];
    }
    if (t == NULL || !t->has_value)
        return 0;
    *value = t->value;
    return 1;
}

void trie_free(Trie *t) {
    /* дети, потом сам узел */
    if (t == NULL)
        return;
    for (int i = 0; i < ALPHABET; i++)
        trie_free(t->next[i]);
    free(t);
}
