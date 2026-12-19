#ifndef EVAL_H
#define EVAL_H

#include "tree.h"
#include "trie.h"

typedef enum {
    EVAL_OK,
    EVAL_NO_VAR,   /* переменной нет в trie */
    EVAL_DIV_ZERO, /* деление на ноль */
    EVAL_DOMAIN,   /* вне области определения: ln(-1), tg(pi/2), ... */
    EVAL_NO_LIMIT  /* предел не существует или не найден */
} EvalStatus;

/* значение выражения при значениях переменных из vars;
   при EVAL_NO_VAR имя переменной копируется в missing (если не NULL) */
EvalStatus eval(const Node *e, const Trie *vars, double *out, char *missing);

/* предел e при var -> point: обычное вычисление, а при 0/0 — правило
   Лопиталя через символьные производные числителя и знаменателя */
EvalStatus limit_at(const Node *e, const char *var, double point, double eps,
                    double *out);

const char *eval_status_str(EvalStatus s);

#endif
