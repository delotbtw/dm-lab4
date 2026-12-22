#include "parser.h"
#include "diff.h"
#include "simplify.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { T_NUM, T_VAR, T_E, T_PI, T_FUNC, T_OP, T_LPAR, T_RPAR, T_COMMA } TokType;

typedef struct {
    /* один токен строки */
    TokType type;
    double value;
    char name[NAME_LEN];
    char op;
    Kind func;
} Token;

// имена функций и узлы, которые для них делаем
static const struct {
    const char *name;
    Kind kind;
} FUNCS[] = {{"sin", N_SIN}, {"cos", N_COS}, {"tg", N_TG},
             {"ctg", N_CTG}, {"ln", N_LN},   {"log", N_LOG}};

static int is_operand_end(const Token *t) {
    /* после такого токена '-' уже бинарный */
    return t->type == T_NUM || t->type == T_VAR || t->type == T_E ||
           t->type == T_PI || t->type == T_RPAR;
}

// токенайзер

static int tokenize(const char *s, Token *out, char *err) {
    /* режет строку на токены, возвращает их число или -1 */
    int n = 0;
    size_t i = 0;
    while (s[i] != '\0') {
        char c = s[i];
        if (isspace((unsigned char)c)) {
            i++;
            continue;
        }
        Token *t = &out[n];
        memset(t, 0, sizeof(Token));
        if (isdigit((unsigned char)c) || c == '.') {
            char *end;
            t->type = T_NUM;
            t->value = strtod(s + i, &end);
            if (end == s + i || !isfinite(t->value)) {
                snprintf(err, ERR_LEN, "неверное число в позиции %zu", i);
                return -1;
            }
            i = end - s;
        } else if (islower((unsigned char)c)) {
            size_t len = 0;
            while (islower((unsigned char)s[i + len]))
                len++;
            if (len >= NAME_LEN) {
                snprintf(err, ERR_LEN, "слишком длинное имя в позиции %zu", i);
                return -1;
            }
            memcpy(t->name, s + i, len);
            t->name[len] = '\0';
            i += len;
            t->type = T_VAR;
            if (strcmp(t->name, "c") == 0 && s[i] == '_') {
                if (strncmp(s + i, "_e", 2) == 0 && !islower((unsigned char)s[i + 2])) {
                    t->type = T_E;
                    i += 2;
                } else if (strncmp(s + i, "_pi", 3) == 0 && !islower((unsigned char)s[i + 3])) {
                    t->type = T_PI;
                    i += 3;
                } else {
                    snprintf(err, ERR_LEN, "неизвестная константа в позиции %zu", i);
                    return -1;
                }
            }
            for (size_t k = 0; k < sizeof(FUNCS) / sizeof(FUNCS[0]); k++) {
                if (t->type == T_VAR && strcmp(t->name, FUNCS[k].name) == 0) {
                    t->type = T_FUNC;
                    t->func = FUNCS[k].kind;
                }
            }
        } else if (strchr("~#+-*/^`", c) != NULL) {
            t->type = T_OP;
            t->op = c;
            // '-' в начале, после '(', ',' или операции это унарный минус
            if (c == '-' && (n == 0 || !is_operand_end(&out[n - 1])))
                t->op = '~';
            i++;
        } else if (c == '(' || c == ')' || c == ',') {
            t->type = c == '(' ? T_LPAR : c == ')' ? T_RPAR : T_COMMA;
            i++;
        } else {
            snprintf(err, ERR_LEN, "недопустимый символ '%c' в позиции %zu", c, i);
            return -1;
        }
        n++;
    }
    return n;
}

// перевод в ОПЗ, сортировочная станция как в лабе 1

static int priority(char op) {
    /* ` ниже всех, '^' выше всех */
    switch (op) {
    case '`':
        return 1;
    case '+':
    case '-':
        return 2;
    case '*':
    case '/':
        return 3;
    case '~':
    case '#':
        return 4;
    case '^':
        return 5;
    }
    return 0;
}

static int is_unary(char op) { return op == '~' || op == '#'; }

static int to_rpn(const Token *in, int n, Token *out, char *err) {
    /* возвращает длину ОПЗ или -1 */
    Token *stack = malloc((n + 1) * sizeof(Token));
    if (stack == NULL) {
        snprintf(err, ERR_LEN, "не хватает памяти");
        return -1;
    }
    int top = -1, m = 0;
    for (int i = 0; i < n; i++) {
        Token t = in[i];
        switch (t.type) {
        case T_NUM:
        case T_VAR:
        case T_E:
        case T_PI:
            out[m++] = t;
            break;
        case T_FUNC:
            if (i + 1 >= n || in[i + 1].type != T_LPAR) {
                snprintf(err, ERR_LEN, "после %s ожидается '('", t.name);
                free(stack);
                return -1;
            }
            stack[++top] = t;
            break;
        case T_LPAR:
            stack[++top] = t;
            break;
        case T_COMMA:
        case T_RPAR:
            while (top >= 0 && stack[top].type != T_LPAR)
                out[m++] = stack[top--];
            if (top < 0) {
                snprintf(err, ERR_LEN, "несогласованные скобки или запятая");
                free(stack);
                return -1;
            }
            if (t.type == T_RPAR) {
                top--;
                if (top >= 0 && stack[top].type == T_FUNC)
                    out[m++] = stack[top--];
            }
            break;
        case T_OP:
            if (!is_unary(t.op)) {
                // '^' правоассоциативна, остальные бинарные левоассоциативны
                while (top >= 0 && stack[top].type == T_OP &&
                       (priority(stack[top].op) > priority(t.op) ||
                        (priority(stack[top].op) == priority(t.op) && t.op != '^')))
                    out[m++] = stack[top--];
            }
            stack[++top] = t;
            break;
        }
    }
    while (top >= 0) {
        if (stack[top].type == T_LPAR) {
            snprintf(err, ERR_LEN, "несогласованные скобки");
            free(stack);
            return -1;
        }
        out[m++] = stack[top--];
    }
    free(stack);
    return m;
}

// построение дерева по ОПЗ

static Node *apply_op(char op, Node *l, Node *r, char *err) {
    /* узел бинарной операции, на ` сразу берём производную */
    switch (op) {
    case '+':
        return mk_add(l, r);
    case '-':
        return mk_sub(l, r);
    case '*':
        return mk_mul(l, r);
    case '/':
        return mk_div(l, r);
    case '^':
        return mk_pow(l, r);
    default: {
        // справа от ` должно быть имя переменной
        if (r->kind != N_VAR) {
            snprintf(err, ERR_LEN, "справа от ` должна быть переменная");
            tree_free(l);
            tree_free(r);
            return NULL;
        }
        Node *d = diff(l, r->name);
        tree_free(l);
        tree_free(r);
        return d;
    }
    }
}

static Node *build_tree(const Token *rpn, int m, char *err) {
    /* дерево по ОПЗ через стек поддеревьев */
    Node **stack = malloc((m + 1) * sizeof(Node *));
    if (stack == NULL) {
        snprintf(err, ERR_LEN, "не хватает памяти");
        return NULL;
    }
    int top = -1;
    err[0] = '\0';
    for (int i = 0; i < m; i++) {
        Token t = rpn[i];
        int need = 0;
        if (t.type == T_FUNC)
            need = t.func == N_LOG ? 2 : 1;
        else if (t.type == T_OP)
            need = is_unary(t.op) ? 1 : 2;
        if (top + 1 < need) {
            snprintf(err, ERR_LEN, "не хватает операнда");
            goto fail;
        }
        Node *res;
        if (t.type == T_NUM) {
            res = node_num(t.value);
        } else if (t.type == T_VAR) {
            res = node_var(t.name);
        } else if (t.type == T_E || t.type == T_PI) {
            res = node_new(t.type == T_E ? N_E : N_PI, NULL, NULL);
        } else if (t.type == T_FUNC && t.func == N_LOG) {
            Node *base = stack[top--];
            Node *a = stack[top--];
            res = mk_log(a, base);
        } else if (t.type == T_FUNC) {
            res = mk_func(t.func, stack[top--]);
        } else if (t.op == '~') {
            res = mk_neg(stack[top--]);
        } else if (t.op == '#') {
            res = mk_inv(stack[top--]);
        } else {
            Node *r = stack[top--];
            Node *l = stack[top--];
            res = apply_op(t.op, l, r, err);
        }
        if (res == NULL) {
            // apply_op мог уже записать свою причину
            if (err[0] == '\0')
                snprintf(err, ERR_LEN, "не хватает памяти");
            goto fail;
        }
        stack[++top] = res;
    }
    if (top != 0) {
        snprintf(err, ERR_LEN, top < 0 ? "пустое выражение" : "лишний операнд");
        goto fail;
    }
    Node *root = stack[0];
    free(stack);
    return root;
fail:
    while (top >= 0)
        tree_free(stack[top--]);
    free(stack);
    return NULL;
}

Node *parse_expr(const char *s, char *err) {
    /* строка -> токены -> ОПЗ -> дерево */
    size_t len = strlen(s);
    Token *tokens = malloc((len + 1) * sizeof(Token));
    Token *rpn = malloc((len + 1) * sizeof(Token));
    Node *root = NULL;
    if (tokens == NULL || rpn == NULL) {
        snprintf(err, ERR_LEN, "не хватает памяти");
        free(tokens);
        free(rpn);
        return NULL;
    }
    int n = tokenize(s, tokens, err);
    if (n >= 0) {
        int m = to_rpn(tokens, n, rpn, err);
        if (m >= 0)
            root = build_tree(rpn, m, err);
    }
    free(tokens);
    free(rpn);
    return root;
}
