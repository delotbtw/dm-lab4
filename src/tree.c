#include "tree.h"
#include <stdlib.h>
#include <string.h>

static int arity(Kind kind) {
    /* сколько детей обязано быть у узла */
    if (kind <= N_PI)
        return 0;
    if ((kind >= N_ADD && kind <= N_POW) || kind == N_LOG)
        return 2;
    return 1;
}

Node *node_new(Kind kind, Node *left, Node *right) {
    /* новый узел; NULL, если нет памяти или на ребёнка её не хватило */
    Node *e = NULL;
    if ((arity(kind) < 1 || left != NULL) && (arity(kind) < 2 || right != NULL))
        e = calloc(1, sizeof(Node));
    if (e == NULL) {
        tree_free(left);
        tree_free(right);
        return NULL;
    }
    e->kind = kind;
    e->left = left;
    e->right = right;
    return e;
}

Node *node_num(double value) {
    Node *e = node_new(N_NUM, NULL, NULL);
    if (e != NULL)
        e->value = value;
    return e;
}

Node *node_var(const char *name) {
    Node *e = node_new(N_VAR, NULL, NULL);
    if (e != NULL)
        strncpy(e->name, name, NAME_LEN - 1);
    return e;
}

Node *tree_copy(const Node *e) {
    if (e == NULL)
        return NULL;
    Node *c = node_new(e->kind, tree_copy(e->left), tree_copy(e->right));
    if (c != NULL) {
        c->value = e->value;
        memcpy(c->name, e->name, NAME_LEN);
    }
    return c;
}

void tree_free(Node *e) {
    /* сначала дети, потом сам узел */
    if (e == NULL)
        return;
    tree_free(e->left);
    tree_free(e->right);
    free(e);
}

int is_num(const Node *e, double value) {
    return e != NULL && e->kind == N_NUM && e->value == value;
}

int tree_cmp(const Node *a, const Node *b) {
    /* сравнение деревьев, как strcmp */
    if (a == b)
        return 0;
    if (a == NULL)
        return -1;
    if (b == NULL)
        return 1;
    if (a->kind != b->kind)
        return a->kind < b->kind ? -1 : 1;
    if (a->kind == N_NUM && a->value != b->value)
        return a->value < b->value ? -1 : 1;
    if (a->kind == N_VAR) {
        int c = strcmp(a->name, b->name);
        if (c != 0)
            return c;
    }
    int c = tree_cmp(a->left, b->left);
    if (c != 0)
        return c;
    return tree_cmp(a->right, b->right);
}

int tree_equal(const Node *a, const Node *b) { return tree_cmp(a, b) == 0; }

int depends_on(const Node *e, const char *var) {
    /* есть ли в дереве переменная var */
    if (e == NULL)
        return 0;
    if (e->kind == N_VAR)
        return strcmp(e->name, var) == 0;
    return depends_on(e->left, var) || depends_on(e->right, var);
}

static int prec(const Node *e) {
    /* приоритет узла, нужен для скобок при печати */
    switch (e->kind) {
    case N_ADD:
    case N_SUB:
        return 1;
    case N_MUL:
    case N_DIV:
        return 2;
    case N_NEG:
    case N_INV:
        return 3;
    case N_POW:
        return 4;
    case N_NUM:
        return e->value < 0 ? 3 : 5;
    default:
        return 5;
    }
}

static void print_child(FILE *f, const Node *child, int need_parens) {
    if (need_parens)
        fputc('(', f);
    tree_print(f, child);
    if (need_parens)
        fputc(')', f);
}

static const char *func_name(Kind k) {
    switch (k) {
    case N_SIN:
        return "sin";
    case N_COS:
        return "cos";
    case N_TG:
        return "tg";
    case N_CTG:
        return "ctg";
    case N_LN:
        return "ln";
    default:
        return "log";
    }
}

void tree_print(FILE *f, const Node *e) {
    /* печать с минимумом скобок */
    int p = prec(e);
    switch (e->kind) {
    case N_NUM:
        fprintf(f, "%.15g", e->value);
        return;
    case N_VAR:
        fputs(e->name, f);
        return;
    case N_E:
        fputs("c_e", f);
        return;
    case N_PI:
        fputs("c_pi", f);
        return;
    case N_NEG:
        fputc('-', f);
        print_child(f, e->left, prec(e->left) < 2);
        return;
    case N_INV:
        fputc('#', f);
        print_child(f, e->left, prec(e->left) < p);
        return;
    case N_SIN:
    case N_COS:
    case N_TG:
    case N_CTG:
    case N_LN:
        fprintf(f, "%s(", func_name(e->kind));
        tree_print(f, e->left);
        fputc(')', f);
        return;
    case N_LOG:
        fputs("log(", f);
        tree_print(f, e->left);
        fputs(", ", f);
        tree_print(f, e->right);
        fputc(')', f);
        return;
    case N_POW:
        print_child(f, e->left, prec(e->left) <= p);
        fputc('^', f);
        print_child(f, e->right, prec(e->right) < p);
        return;
    case N_MUL:
        // c * (1/d) печатаем как c/d
        if (e->right->kind == N_DIV && is_num(e->right->left, 1)) {
            print_child(f, e->left, prec(e->left) < p);
            fputc('/', f);
            print_child(f, e->right->right, prec(e->right->right) <= p);
            return;
        }
        print_child(f, e->left, prec(e->left) < p);
        fputc('*', f);
        print_child(f, e->right, prec(e->right) < p);
        return;
    default: {
        const char *op = e->kind == N_ADD   ? " + "
                         : e->kind == N_SUB ? " - "
                                            : "/";
        int strict = e->kind == N_SUB || e->kind == N_DIV;
        print_child(f, e->left, prec(e->left) < p);
        fputs(op, f);
        print_child(f, e->right,
                    prec(e->right) < p || (strict && prec(e->right) == p));
        return;
    }
    }
}
