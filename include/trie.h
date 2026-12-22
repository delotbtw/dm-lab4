#ifndef TRIE_H
#define TRIE_H

#define ALPHABET 26

typedef struct Trie {
    /* узел префиксного дерева: имя переменной -> значение */
    // дети по буквам a..z
    struct Trie *next[ALPHABET];
    int has_value;
    double value;
} Trie;

Trie *trie_new(void);
// 0, если имя неправильное или нет памяти
int trie_set(Trie *t, const char *name, double value);
int trie_get(const Trie *t, const char *name, double *value);
void trie_free(Trie *t);

#endif
