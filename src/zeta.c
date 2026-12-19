#include "zeta.h"
#include "diff.h"
#include "eval.h"
#include "parser.h"
#include "simplify.h"
#include <math.h>

#define PI_VALUE 3.14159265358979323846

ZetaStatus zeta_even(int k, double eps, double *zeta, double *bernoulli) {
    if (k < 1 || k > ZETA_K_MAX || eps <= 0)
        return ZETA_BAD_ARG;
    char err[ERR_LEN];
    Node *g = parse_expr("x/(c_e^x - 1)", err);
    for (int i = 0; i < 2 * k; i++) {
        Node *d = diff(g, "x");
        tree_free(g);
        g = d;
    }
    /* в нуле у G^(2k) неопределённость 0/0, поэтому берём предел */
    double b;
    EvalStatus st = limit_at(g, "x", 0, eps, &b);
    tree_free(g);
    if (st != EVAL_OK)
        return ZETA_FAIL;

    double fact = 1;
    for (int i = 2; i <= 2 * k; i++)
        fact *= i;
    double sign = k % 2 == 1 ? 1 : -1;
    *bernoulli = b;
    *zeta = sign * b * pow(2 * PI_VALUE, 2 * k) / (2 * fact);
    return ZETA_OK;
}

ZetaStatus zeta3(double eps, double *zeta, long *terms) {
    if (eps <= 0)
        return ZETA_BAD_ARG;
    char err[ERR_LEN];
    /* t = G^(n)/n!; переход t -> t'/(n+1) не даёт расти факториалу */
    Node *t = parse_expr("~ln(1-x)/(1-x)", err);
    Trie *vars = trie_new();
    trie_set(vars, "x", 0);
    double sum = 0;
    long n = 0;
    ZetaStatus res = ZETA_OK;
    do {
        n++;
        Node *d = diff(t, "x");
        tree_free(t);
        t = mk_div(d, node_num(n));
        double h;
        if (eval(t, vars, &h, NULL) != EVAL_OK) {
            res = ZETA_FAIL;
            break;
        }
        sum += h / ((double)n * n);
        /* хвост ряда: 1/2 * sum_{m>n} H_m/m^2 <= (ln n + 2)/(2n) */
    } while ((log((double)n) + 2) / (2.0 * n) >= eps);
    tree_free(t);
    trie_free(vars);
    *zeta = sum / 2;
    *terms = n;
    return res;
}
