#ifndef TREE_H
#define TREE_H

#include <stdio.h>

#define NAME_LEN 32

typedef enum {
    /* виды узлов дерева */
    N_NUM,
    N_VAR,
    N_E,
    N_PI,
    N_NEG,
    N_INV,
    N_ADD,
    N_SUB,
    N_MUL,
    N_DIV,
    N_POW,
    N_SIN,
    N_COS,
    N_TG,
    N_CTG,
    N_LN,
    N_LOG
} Kind;

typedef struct Node {
    /* узел дерева выражения */
    Kind kind;
    // value только у чисел, name только у переменных
    double value;
    char name[NAME_LEN];
    struct Node *left;
    struct Node *right;
} Node;

void *xmalloc(size_t size);
Node *node_new(Kind kind, Node *left, Node *right);
Node *node_num(double value);
Node *node_var(const char *name);
Node *tree_copy(const Node *e);
void tree_free(Node *e);

int is_num(const Node *e, double value);
int tree_cmp(const Node *a, const Node *b);
int tree_equal(const Node *a, const Node *b);
int depends_on(const Node *e, const char *var);
int tree_size(const Node *e);

void tree_print(FILE *f, const Node *e);

#endif
