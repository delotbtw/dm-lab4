#ifndef TRIE_H
#define TRIE_H

#define ALPHABET 26

/* префиксное дерево: имя переменной (строчные латинские буквы) -> значение */
typedef struct Trie {
    struct Trie *next[ALPHABET];
    int has_value;
    double value;
} Trie;

Trie *trie_new(void);
int trie_set(Trie *t, const char *name, double value); /* 0 при неверном имени */
int trie_get(const Trie *t, const char *name, double *value);
void trie_free(Trie *t);

#endif
