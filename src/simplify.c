#include "simplify.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ---------- суммы: список пар (коэффициент, слагаемое) ---------- */

typedef struct {
    double coef;
    Node *term; /* NULL означает числовое слагаемое */
} Term;

typedef struct {
    Term *a;
    int n, cap;
} Terms;

static void terms_push(Terms *t, double coef, Node *term) {
    if (t->n == t->cap) {
        t->cap = t->cap ? t->cap * 2 : 8;
        t->a = realloc(t->a, t->cap * sizeof(Term));
        if (t->a == NULL)
            exit(1);
    }
    t->a[t->n].coef = coef;
    t->a[t->n].term = term;
    t->n++;
}

/* отделяет числовой множитель: 3*x -> (3, x), -x -> (-1, x), 5 -> (5, NULL) */
static Node *split_coef(Node *e, double *coef) {
    *coef = 1;
    for (;;) {
        if (e->kind == N_NUM) {
            *coef *= e->value;
            tree_free(e);
            return NULL;
        }
        if (e->kind == N_NEG) {
            Node *in = e->left;
            free(e);
            *coef = -*coef;
            e = in;
        } else if (e->kind == N_MUL && e->left->kind == N_NUM) {
            Node *rest = e->right;
            *coef *= e->left->value;
            free(e->left);
            free(e);
            e = rest;
        } else {
            return e;
        }
    }
}

static int is_sum_node(const Node *e) {
    return e->kind == N_ADD || e->kind == N_SUB;
}

static int has_sum_factor(const Node *e);
static Node *distribute(Node *prod, Terms *parts);
static Node *with_coef(double coef, Node *core);

/* раскладывает сумму на слагаемые; произведение, в котором есть сумма
   в первой степени, здесь раскрывается: c*(a+b)*r -> c*a*r + c*b*r.
   Раскрываем только на этом этапе, иначе сумма может пропасть раньше,
   чем сократится с такой же суммой в знаменателе. */
static void sum_collect(Terms *t, Node *e, double sign) {
    Node *l = e->left, *r = e->right;
    switch (e->kind) {
    case N_ADD:
        free(e);
        sum_collect(t, l, sign);
        sum_collect(t, r, sign);
        return;
    case N_SUB:
        free(e);
        sum_collect(t, l, sign);
        sum_collect(t, r, -sign);
        return;
    case N_NEG:
        free(e);
        sum_collect(t, l, -sign);
        return;
    default: {
        double c;
        Node *rest = split_coef(e, &c);
        if (rest != NULL && is_sum_node(rest)) {
            sum_collect(t, rest, sign * c);
        } else if (rest != NULL && has_sum_factor(rest)) {
            Terms parts = {0};
            Node *other = distribute(rest, &parts);
            for (int i = 0; i < parts.n; i++) {
                Node *piece = mk_mul(tree_copy(other),
                                     with_coef(parts.a[i].coef, parts.a[i].term));
                sum_collect(t, piece, sign * c);
            }
            free(parts.a);
            tree_free(other);
        } else {
            terms_push(t, sign * c, rest);
        }
    }
    }
}

static Node *with_coef(double coef, Node *core) {
    if (core == NULL)
        return node_num(coef);
    if (coef == 1)
        return core;
    if (coef == -1)
        return node_new(N_NEG, core, NULL);
    return node_new(N_MUL, node_num(coef), core);
}

static int term_cmp(const void *pa, const void *pb) {
    const Term *a = pa, *b = pb;
    return tree_cmp(a->term, b->term);
}

/* приведение подобных и сборка суммы обратно в бинарное дерево */
static Node *build_sum(Terms *t) {
    qsort(t->a, t->n, sizeof(Term), term_cmp);
    int m = 0;
    for (int i = 0; i < t->n; i++) {
        if (m > 0 && tree_equal(t->a[m - 1].term, t->a[i].term)) {
            t->a[m - 1].coef += t->a[i].coef;
            tree_free(t->a[i].term);
        } else {
            t->a[m++] = t->a[i];
        }
    }
    /* отрицательную константу ставим в конец: x^2 - 1, а не -1 + x^2 */
    if (m > 1 && t->a[0].term == NULL && t->a[0].coef < 0) {
        Term c = t->a[0];
        memmove(t->a, t->a + 1, (m - 1) * sizeof(Term));
        t->a[m - 1] = c;
    }
    Node *acc = NULL;
    for (int i = 0; i < m; i++) {
        double c = t->a[i].coef;
        if (c == 0) {
            tree_free(t->a[i].term);
            continue;
        }
        if (acc == NULL)
            acc = with_coef(c, t->a[i].term);
        else if (c > 0)
            acc = node_new(N_ADD, acc, with_coef(c, t->a[i].term));
        else
            acc = node_new(N_SUB, acc, with_coef(-c, t->a[i].term));
    }
    free(t->a);
    return acc ? acc : node_num(0);
}

Node *mk_add(Node *a, Node *b) {
    Terms t = {0};
    sum_collect(&t, a, 1);
    sum_collect(&t, b, 1);
    return build_sum(&t);
}

Node *mk_sub(Node *a, Node *b) {
    Terms t = {0};
    sum_collect(&t, a, 1);
    sum_collect(&t, b, -1);
    return build_sum(&t);
}

Node *mk_neg(Node *a) {
    Terms t = {0};
    sum_collect(&t, a, -1);
    return build_sum(&t);
}

/* ---------- произведения: коэффициент и список (основание, степень) ---------- */

typedef struct {
    Node *base;
    Node *exp;
} Factor;

typedef struct {
    Factor *a;
    int n, cap;
    double coef;
} Factors;

static void factors_push(Factors *f, Node *base, Node *exp) {
    if (f->n == f->cap) {
        f->cap = f->cap ? f->cap * 2 : 8;
        f->a = realloc(f->a, f->cap * sizeof(Factor));
        if (f->a == NULL)
            exit(1);
    }
    f->a[f->n].base = base;
    f->a[f->n].exp = exp;
    f->n++;
}

static int is_int(const Node *e) {
    return e->kind == N_NUM && e->value == floor(e->value) &&
           fabs(e->value) < 1e15;
}

/* раскладывает e^exp на множители; степень раскрывается внутрь
   произведения только при целом показателе: (x*y)^2 = x^2*y^2,
   а (x*y)^0.5 оставляем как есть */
static void prod_collect(Factors *f, Node *e, Node *exp) {
    Node *l = e->left, *r = e->right;
    switch (e->kind) {
    case N_NUM:
        if (exp->kind == N_NUM) {
            double v = pow(e->value, exp->value);
            if (isfinite(v)) {
                f->coef *= v;
                tree_free(e);
                tree_free(exp);
                return;
            }
        }
        break;
    case N_MUL:
        if (!is_int(exp))
            break;
        free(e);
        prod_collect(f, l, tree_copy(exp));
        prod_collect(f, r, exp);
        return;
    case N_DIV:
        if (!is_int(exp))
            break;
        free(e);
        prod_collect(f, l, tree_copy(exp));
        prod_collect(f, r, mk_neg(exp));
        return;
    case N_INV:
        if (!is_int(exp))
            break;
        free(e);
        prod_collect(f, l, mk_neg(exp));
        return;
    case N_NEG:
        if (!is_int(exp))
            break;
        if (fmod(exp->value, 2) != 0)
            f->coef = -f->coef;
        free(e);
        prod_collect(f, l, exp);
        return;
    case N_POW:
        if (!is_int(exp))
            break;
        free(e);
        prod_collect(f, l, mk_mul(r, exp));
        return;
    default:
        break;
    }
    factors_push(f, e, exp);
}

static int factor_cmp(const void *pa, const void *pb) {
    const Factor *a = pa, *b = pb;
    return tree_cmp(a->base, b->base);
}

static Node *power_node(Node *base, Node *exp) {
    if (is_num(exp, 1)) {
        tree_free(exp);
        return base;
    }
    return node_new(N_POW, base, exp);
}

static Node *chain_mul(Node *acc, Node *x) {
    return acc ? node_new(N_MUL, acc, x) : x;
}

/* сборка: коэффициент * (числитель / знаменатель); в знаменатель уходят
   множители с отрицательным числовым показателем */
static Node *rebuild_product(Factors *f) {
    Node *num = NULL, *den = NULL;
    for (int i = 0; i < f->n; i++) {
        Node *exp = f->a[i].exp;
        if (exp->kind == N_NUM && exp->value < 0) {
            exp->value = -exp->value;
            den = chain_mul(den, power_node(f->a[i].base, exp));
        } else {
            num = chain_mul(num, power_node(f->a[i].base, exp));
        }
    }
    double coef = f->coef;
    free(f->a);
    if (den != NULL)
        num = node_new(N_DIV, num ? num : node_num(1), den);
    return with_coef(coef, num);
}

static void factors_free(Factors *f) {
    for (int i = 0; i < f->n; i++) {
        tree_free(f->a[i].base);
        tree_free(f->a[i].exp);
    }
    free(f->a);
}

static Node *build_product(Factors *f) {
    if (f->coef == 0) {
        factors_free(f);
        return node_num(0);
    }
    /* одинаковые основания: a^p * a^q = a^(p+q) */
    qsort(f->a, f->n, sizeof(Factor), factor_cmp);
    int m = 0;
    for (int i = 0; i < f->n; i++) {
        if (m > 0 && tree_equal(f->a[m - 1].base, f->a[i].base)) {
            f->a[m - 1].exp = mk_add(f->a[m - 1].exp, f->a[i].exp);
            tree_free(f->a[i].base);
        } else {
            f->a[m++] = f->a[i];
        }
    }
    f->n = m;
    m = 0;
    for (int i = 0; i < f->n; i++) {
        Factor x = f->a[i];
        if (is_num(x.exp, 0) || is_num(x.base, 1)) {
            tree_free(x.base);
            tree_free(x.exp);
            continue;
        }
        if (x.base->kind == N_NUM && x.exp->kind == N_NUM) {
            double v = pow(x.base->value, x.exp->value);
            if (isfinite(v)) {
                f->coef *= v;
                tree_free(x.base);
                tree_free(x.exp);
                continue;
            }
        }
        f->a[m++] = x;
    }
    f->n = m;
    if (f->coef == 0) {
        factors_free(f);
        return node_num(0);
    }

    return rebuild_product(f);
}

/* есть ли среди множителей числителя сумма (в первой степени) */
static int has_sum_factor(const Node *e) {
    if (is_sum_node(e))
        return 1;
    if (e->kind == N_MUL)
        return has_sum_factor(e->left) || has_sum_factor(e->right);
    if (e->kind == N_DIV)
        return has_sum_factor(e->left);
    return 0;
}

/* вынимает из произведения первую сумму: её слагаемые идут в parts,
   возвращается произведение остальных множителей */
static Node *distribute(Node *prod, Terms *parts) {
    Factors f = {0};
    f.coef = 1;
    prod_collect(&f, prod, node_num(1));
    for (int i = 0; i < f.n; i++) {
        if (is_sum_node(f.a[i].base) && is_num(f.a[i].exp, 1)) {
            sum_collect(parts, f.a[i].base, 1);
            tree_free(f.a[i].exp);
            f.a[i] = f.a[--f.n];
            break;
        }
    }
    qsort(f.a, f.n, sizeof(Factor), factor_cmp);
    return rebuild_product(&f);
}

Node *mk_mul(Node *a, Node *b) {
    Factors f = {0};
    f.coef = 1;
    prod_collect(&f, a, node_num(1));
    prod_collect(&f, b, node_num(1));
    return build_product(&f);
}

Node *mk_div(Node *a, Node *b) {
    Factors f = {0};
    f.coef = 1;
    prod_collect(&f, a, node_num(1));
    prod_collect(&f, b, node_num(-1));
    return build_product(&f);
}

Node *mk_inv(Node *a) {
    Factors f = {0};
    f.coef = 1;
    prod_collect(&f, a, node_num(-1));
    return build_product(&f);
}

Node *mk_pow(Node *a, Node *b) {
    if (is_num(b, 0) || is_num(a, 1)) {
        tree_free(a);
        tree_free(b);
        return node_num(1);
    }
    if (is_num(b, 1)) {
        tree_free(b);
        return a;
    }
    if (a->kind == N_NUM && b->kind == N_NUM) {
        double v = pow(a->value, b->value);
        if (isfinite(v)) {
            tree_free(a);
            tree_free(b);
            return node_num(v);
        }
    }
    Factors f = {0};
    f.coef = 1;
    prod_collect(&f, a, b);
    return build_product(&f);
}

/* ---------- функции: табличные значения в 0, 1, e, pi ---------- */

Node *mk_func(Kind kind, Node *a) {
    double v = NAN;
    int zero = is_num(a, 0), pi = a->kind == N_PI;
    if (kind == N_SIN && (zero || pi))
        v = 0;
    else if (kind == N_COS && zero)
        v = 1;
    else if (kind == N_COS && pi)
        v = -1;
    else if (kind == N_TG && (zero || pi))
        v = 0;
    else if (kind == N_LN && is_num(a, 1))
        v = 0;
    else if (kind == N_LN && a->kind == N_E)
        v = 1;
    if (!isnan(v)) {
        tree_free(a);
        return node_num(v);
    }
    if (kind == N_LN && a->kind == N_POW && a->left->kind == N_E) {
        Node *exp = a->right;
        tree_free(a->left);
        free(a);
        return exp;
    }
    return node_new(kind, a, NULL);
}

Node *mk_log(Node *a, Node *base) {
    if (is_num(a, 1) || tree_equal(a, base)) {
        double v = is_num(a, 1) ? 0 : 1;
        tree_free(a);
        tree_free(base);
        return node_num(v);
    }
    if (base->kind == N_E) {
        tree_free(base);
        return mk_func(N_LN, a);
    }
    return node_new(N_LOG, a, base);
}

Node *simplify(Node *e) {
    if (e == NULL)
        return NULL;
    Node *l = simplify(e->left), *r = simplify(e->right);
    Kind k = e->kind;
    if (k == N_NUM || k == N_VAR || k == N_E || k == N_PI) {
        e->left = l;
        e->right = r;
        return e;
    }
    free(e);
    switch (k) {
    case N_NEG:
        return mk_neg(l);
    case N_INV:
        return mk_inv(l);
    case N_ADD:
        return mk_add(l, r);
    case N_SUB:
        return mk_sub(l, r);
    case N_MUL:
        return mk_mul(l, r);
    case N_DIV:
        return mk_div(l, r);
    case N_POW:
        return mk_pow(l, r);
    case N_LOG:
        return mk_log(l, r);
    default:
        return mk_func(k, l);
    }
}

/* ---------- общий знаменатель ---------- */

static void den_update(Factors *d, const Node *base, double k) {
    for (int i = 0; i < d->n; i++) {
        if (tree_equal(d->a[i].base, base)) {
            if (d->a[i].exp->value < k)
                d->a[i].exp->value = k;
            return;
        }
    }
    factors_push(d, tree_copy(base), node_num(k));
}

static void scan_den_factors(Factors *d, const Node *e) {
    if (e->kind == N_MUL) {
        scan_den_factors(d, e->left);
        scan_den_factors(d, e->right);
    } else if (e->kind == N_POW && e->right->kind == N_NUM) {
        den_update(d, e->left, e->right->value);
    } else {
        den_update(d, e, 1);
    }
}

static void scan_den(Factors *d, const Node *e) {
    switch (e->kind) {
    case N_ADD:
    case N_SUB:
    case N_MUL:
        scan_den(d, e->left);
        scan_den(d, e->right);
        return;
    case N_NEG:
        scan_den(d, e->left);
        return;
    case N_DIV:
        scan_den(d, e->left);
        scan_den_factors(d, e->right);
        return;
    default:
        return;
    }
}

void together(Node *e, Node **num, Node **den) {
    Factors d = {0};
    scan_den(&d, e);
    Node *D = node_num(1);
    for (int i = 0; i < d.n; i++)
        D = mk_mul(D, mk_pow(d.a[i].base, d.a[i].exp));
    free(d.a);
    /* каждое слагаемое умножаем на D отдельно: его знаменатель сокращается
       с D раньше, чем раскроются скобки */
    Terms t = {0};
    sum_collect(&t, e, 1);
    Node *acc = node_num(0);
    for (int i = 0; i < t.n; i++)
        acc = mk_add(acc, mk_mul(with_coef(t.a[i].coef, t.a[i].term), tree_copy(D)));
    free(t.a);
    *num = acc;
    *den = D;
}
