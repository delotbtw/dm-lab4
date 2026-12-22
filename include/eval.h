#ifndef EVAL_H
#define EVAL_H

#include "tree.h"
#include "trie.h"

typedef enum {
    /* что может пойти не так при вычислении */
    EVAL_OK,
    // переменной нет в trie
    EVAL_NO_VAR,
    EVAL_DIV_ZERO,
    // ln(-1), tg(pi/2) и прочее
    EVAL_DOMAIN,
    // предела нет или не нашли
    EVAL_NO_LIMIT,
    EVAL_NO_MEM
} EvalStatus;

// значение e при переменных из vars; при EVAL_NO_VAR имя кладётся в missing
EvalStatus eval(const Node *e, const Trie *vars, double *out, char *missing);

// предел e при var -> point, на 0/0 работает Лопиталь
EvalStatus limit_at(const Node *e, const char *var, double point, double eps,
                    double *out);

const char *eval_status_str(EvalStatus s);

#endif
