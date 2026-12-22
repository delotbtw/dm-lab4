#include "zeta.h"
#include "diff.h"
#include "eval.h"
#include "parser.h"
#include "simplify.h"
#include <math.h>

#define PI_VALUE 3.14159265358979323846

ZetaStatus zeta_even(int k, double eps, double *zeta, double *bernoulli) {
    /* zeta(2k) по формуле Эйлера, B_2k как 2k-я производная ЭПФ в нуле */
    if (k < 1 || k > ZETA_K_MAX || eps <= 0)
        return ZETA_BAD_ARG;
    char err[ERR_LEN];
    Node *g = parse_expr("x/(c_e^x - 1)", err);
    for (int i = 0; i < 2 * k; i++) {
        Node *d = diff(g, "x");
        tree_free(g);
        g = d;
    }
    // в нуле там 0/0, поэтому предел
    double b;
    EvalStatus st = limit_at(g, "x", 0, eps, &b);
    tree_free(g);
    if (st != EVAL_OK)
        return st == EVAL_NO_MEM ? ZETA_NO_MEM : ZETA_FAIL;

    double fact = 1;
    for (int i = 2; i <= 2 * k; i++)
        fact *= i;
    double sign = k % 2 == 1 ? 1 : -1;
    *bernoulli = b;
    *zeta = sign * b * pow(2 * PI_VALUE, 2 * k) / (2 * fact);
    return ZETA_OK;
}

ZetaStatus zeta3(double eps, double *zeta, long *terms) {
    /* zeta(3) с точностью eps, H_n как значение в нуле */
    if (eps <= 0)
        return ZETA_BAD_ARG;
    char err[ERR_LEN];
    // делим на n каждый шаг, чтобы n! не переполнил double
    Node *t = parse_expr("~ln(1-x)/(1-x)", err);
    Trie *vars = trie_new();
    if (t == NULL || !trie_set(vars, "x", 0)) {
        tree_free(t);
        trie_free(vars);
        return ZETA_NO_MEM;
    }
    double sum = 0;
    long n = 0;
    ZetaStatus res = ZETA_OK;
    do {
        n++;
        Node *d = diff(t, "x");
        tree_free(t);
        t = mk_div(d, node_num(n));
        if (t == NULL) {
            res = ZETA_NO_MEM;
            break;
        }
        double h;
        if (eval(t, vars, &h, NULL) != EVAL_OK) {
            res = ZETA_FAIL;
            break;
        }
        sum += h / ((double)n * n);
        // хвост: 1/2 * sum_{m>n} H_m/m**2 <= (ln n + 2)/(2n)
    } while ((log((double)n) + 2) / (2.0 * n) >= eps);
    // чистим за собой память :)
    tree_free(t);
    trie_free(vars);
    *zeta = sum / 2;
    *terms = n;
    return res;
}
