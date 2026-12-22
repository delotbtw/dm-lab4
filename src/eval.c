#include "eval.h"
#include "diff.h"
#include "simplify.h"
#include <math.h>
#include <string.h>

#define E_VALUE 2.71828182845904523536
#define PI_VALUE 3.14159265358979323846
#define ZERO_EPS 1e-12
#define MAX_LHOPITAL 200

EvalStatus eval(const Node *e, const Trie *vars, double *out, char *missing) {
    /* сначала дети, потом узел; ошибка сразу идёт наверх */
    double l = 0, r = 0;
    EvalStatus st;
    if (e->left != NULL && (st = eval(e->left, vars, &l, missing)) != EVAL_OK)
        return st;
    if (e->right != NULL && (st = eval(e->right, vars, &r, missing)) != EVAL_OK)
        return st;
    double v;
    switch (e->kind) {
    case N_NUM:
        v = e->value;
        break;
    case N_VAR:
        if (!trie_get(vars, e->name, &v)) {
            if (missing != NULL)
                strcpy(missing, e->name);
            return EVAL_NO_VAR;
        }
        break;
    case N_E:
        v = E_VALUE;
        break;
    case N_PI:
        v = PI_VALUE;
        break;
    case N_NEG:
        v = -l;
        break;
    case N_INV:
        if (l == 0)
            return EVAL_DIV_ZERO;
        v = 1 / l;
        break;
    case N_ADD:
        v = l + r;
        break;
    case N_SUB:
        v = l - r;
        break;
    case N_MUL:
        v = l * r;
        break;
    case N_DIV:
        if (r == 0)
            return EVAL_DIV_ZERO;
        v = l / r;
        break;
    case N_POW:
        if (l == 0 && r < 0)
            return EVAL_DIV_ZERO;
        v = pow(l, r);
        break;
    case N_SIN:
        v = sin(l);
        break;
    case N_COS:
        v = cos(l);
        break;
    case N_TG:
        if (fabs(cos(l)) < ZERO_EPS)
            return EVAL_DOMAIN;
        v = tan(l);
        break;
    case N_CTG:
        if (fabs(sin(l)) < ZERO_EPS)
            return EVAL_DOMAIN;
        v = cos(l) / sin(l);
        break;
    case N_LN:
        if (l <= 0)
            return EVAL_DOMAIN;
        v = log(l);
        break;
    case N_LOG:
        if (l <= 0 || r <= 0 || r == 1)
            return EVAL_DOMAIN;
        v = log(l) / log(r);
        break;
    default:
        return EVAL_DOMAIN;
    }
    if (!isfinite(v))
        return EVAL_DOMAIN;
    *out = v;
    return EVAL_OK;
}

EvalStatus limit_at(const Node *e, const char *var, double point, double eps,
                    double *out) {
    /* обычный eval, а на 0/0 общий знаменатель и Лопиталь */
    Trie *vars = trie_new();
    if (e == NULL || !trie_set(vars, var, point)) {
        trie_free(vars);
        return EVAL_NO_MEM;
    }
    EvalStatus st = eval(e, vars, out, NULL);
    if (st != EVAL_DIV_ZERO) {
        trie_free(vars);
        return st;
    }
    // дифференцируем N и D, пока D(point) не станет ненулевым
    Node *num, *den;
    together(tree_copy(e), &num, &den);
    st = EVAL_NO_LIMIT;
    for (int i = 0; i < MAX_LHOPITAL; i++) {
        if (num == NULL || den == NULL) {
            st = EVAL_NO_MEM;
            break;
        }
        double n0, d0;
        EvalStatus sn = eval(num, vars, &n0, NULL);
        EvalStatus sd = eval(den, vars, &d0, NULL);
        if (sn != EVAL_OK || sd != EVAL_OK) {
            st = sn != EVAL_OK ? sn : sd;
            break;
        }
        if (fabs(d0) > eps) {
            *out = n0 / d0;
            st = EVAL_OK;
            break;
        }
        if (fabs(n0) > eps)
            break;
        Node *dn = diff(num, var), *dd = diff(den, var);
        tree_free(num);
        tree_free(den);
        num = dn;
        den = dd;
    }
    // чистим за собой память :))
    tree_free(num);
    tree_free(den);
    trie_free(vars);
    return st;
}

const char *eval_status_str(EvalStatus s) {
    /* текст ошибки для печати */
    switch (s) {
    case EVAL_OK:
        return "ok";
    case EVAL_NO_VAR:
        return "нет значения переменной";
    case EVAL_DIV_ZERO:
        return "деление на ноль";
    case EVAL_DOMAIN:
        return "вне области определения";
    case EVAL_NO_MEM:
        return "не хватает памяти";
    default:
        return "предел не найден";
    }
}
