#include "trie.h"
#include <stdio.h>
#include <stdlib.h>

Trie *trie_new(void) {
    Trie *t = calloc(1, sizeof(Trie));
    if (t == NULL) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }
    return t;
}

int trie_set(Trie *t, const char *name, double value) {
    if (name[0] == '\0')
        return 0;
    for (const char *p = name; *p; p++)
        if (*p < 'a' || *p > 'z')
            return 0;
    for (const char *p = name; *p; p++) {
        int i = *p - 'a';
        if (t->next[i] == NULL)
            t->next[i] = trie_new();
        t = t->next[i];
    }
    t->has_value = 1;
    t->value = value;
    return 1;
}

int trie_get(const Trie *t, const char *name, double *value) {
    for (const char *p = name; *p && t != NULL; p++) {
        if (*p < 'a' || *p > 'z')
            return 0;
        t = t->next[*p - 'a'];
    }
    if (t == NULL || !t->has_value)
        return 0;
    *value = t->value;
    return 1;
}

void trie_free(Trie *t) {
    if (t == NULL)
        return;
    for (int i = 0; i < ALPHABET; i++)
        trie_free(t->next[i]);
    free(t);
}
