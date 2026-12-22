#include "diff.h"
#include "simplify.h"
#include <stdlib.h>

#define C(e) tree_copy(e)

Node *diff(const Node *e, const char *v) {
    /* производная по таблице, всё строится через mk_* */
    if (e == NULL)
        return NULL;
    if (!depends_on(e, v))
        return node_num(0);
    const Node *a = e->left, *b = e->right;
    switch (e->kind) {
    case N_VAR:
        return node_num(1);
    case N_NEG:
        return mk_neg(diff(a, v));
    // (#a)' = -a' * a**(-2)
    case N_INV:
        return mk_neg(mk_mul(diff(a, v), mk_pow(C(a), node_num(-2))));
    case N_ADD:
        return mk_add(diff(a, v), diff(b, v));
    case N_SUB:
        return mk_sub(diff(a, v), diff(b, v));
    // (ab)' = a'b + ab'
    case N_MUL:
        return mk_add(mk_mul(diff(a, v), C(b)), mk_mul(C(a), diff(b, v)));
    // (a/b)' = a'/b - a*b' * b**(-2), так степени b потом склеиваются
    case N_DIV:
        return mk_sub(mk_div(diff(a, v), C(b)),
                      mk_mul(mk_mul(C(a), diff(b, v)), mk_pow(C(b), node_num(-2))));
    case N_POW:
        // (a**c)' = c * a**(c-1) * a'
        if (!depends_on(b, v))
            return mk_mul(mk_mul(C(b), mk_pow(C(a), mk_sub(C(b), node_num(1)))),
                          diff(a, v));
        // (c**b)' = c**b * ln(c) * b'
        if (!depends_on(a, v))
            return mk_mul(mk_mul(C(e), mk_func(N_LN, C(a))), diff(b, v));
        // (a**b)' = a**b * (b'*ln(a) + b*a'/a)
        return mk_mul(C(e), mk_add(mk_mul(diff(b, v), mk_func(N_LN, C(a))),
                                   mk_div(mk_mul(C(b), diff(a, v)), C(a))));
    case N_SIN:
        return mk_mul(mk_func(N_COS, C(a)), diff(a, v));
    case N_COS:
        return mk_neg(mk_mul(mk_func(N_SIN, C(a)), diff(a, v)));
    // (tg a)' = a' * cos(a)**(-2)
    case N_TG:
        return mk_mul(diff(a, v), mk_pow(mk_func(N_COS, C(a)), node_num(-2)));
    // (ctg a)' = -a' * sin(a)**(-2)
    case N_CTG:
        return mk_neg(mk_mul(diff(a, v), mk_pow(mk_func(N_SIN, C(a)), node_num(-2))));
    case N_LN:
        return mk_div(diff(a, v), C(a));
    // log(a, b) = ln(a)/ln(b)
    case N_LOG: {
        Node *t = mk_div(mk_func(N_LN, C(a)), mk_func(N_LN, C(b)));
        Node *d = diff(t, v);
        tree_free(t);
        return d;
    }
    default:
        return node_num(0);
    }
}
