#include "diff.h"
#include "eval.h"
#include "parser.h"
#include "trie.h"
#include "zeta.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// порог нуля в пределах, допуск сверки и сколько членов проверяем
#define LIMIT_EPS 1e-9
#define CHECK_EPS 1e-6
#define TERMS 7

static void show(const char *label, const Node *e) {
    /* печать дерева с подписью */
    printf("%s", label);
    tree_print(stdout, e);
    printf("\n");
}

// 31 задание
typedef struct {
    /* задача из 21-30 и ручной ответ к ней */
    int task;
    const char *g;
    // 1 для ЭПФ, 0 для ОПФ
    int egf;
    double expected[TERMS];
} GfCase;

static const GfCase CASES[] = {
    {21, "x/(1-x-x^2)", 0, {0, 1, 1, 2, 3, 5, 8}},
    {22, "(1-(1-4*x)^0.5)/(2*x)", 0, {1, 1, 2, 5, 14, 42, 132}},
    {23, "x/(c_e^x-1)", 1, {1, -1.0 / 2, 1.0 / 6, 0, -1.0 / 30, 0, 1.0 / 42}},
    {24, "~ln(1-x)/(1-x)", 0, {0, 1, 3.0 / 2, 11.0 / 6, 25.0 / 12, 137.0 / 60, 49.0 / 20}},
    {25, "c_e^(c_e^x-1)", 1, {1, 1, 2, 5, 15, 52, 203}},
    {26, "(1+sin(x))/cos(x)", 1, {1, 1, 1, 2, 5, 16, 61}},
    {27, "x/ln(1+x)", 1, {1, 1.0 / 2, -1.0 / 6, 1.0 / 4, -19.0 / 30, 9.0 / 4, -863.0 / 84}},
    {28, "1/(1-4*x)^0.5", 0, {1, 2, 6, 20, 70, 252, 924}},
    {29, "c_e^(cos(sin(x))-1)", 1, {1, 0, -1, 0, 8, 0, -127}},
    {30, "c_e^~x/(1-x)", 1, {1, 0, 1, 2, 9, 44, 265}},
};

static void validate(const GfCase *c) {
    /* a_n это n-я производная в нуле, для ОПФ ещё делим на n! */
    char err[ERR_LEN];
    Node *g = parse_expr(c->g, err);
    if (g == NULL) {
        printf("%d. ошибка: %s\n", c->task, err);
        return;
    }
    printf("%d. %s G(x) = ", c->task, c->egf ? "ЭПФ" : "ОПФ");
    tree_print(stdout, g);
    printf("\n   ");
    double fact = 1;
    int ok = 1;
    for (int n = 0; n < TERMS; n++) {
        if (n > 0)
            fact *= n;
        double v;
        EvalStatus st = limit_at(g, "x", 0, LIMIT_EPS, &v);
        if (st != EVAL_OK) {
            printf(" [%s]", eval_status_str(st));
            ok = 0;
        } else {
            // + 0.0 убирает -0 при печати
            double a = (c->egf ? v : v / fact) + 0.0;
            printf(" %.6g", a);
            if (fabs(a - c->expected[n]) > CHECK_EPS * (1 + fabs(c->expected[n])))
                ok = 0;
        }
        Node *d = diff(g, "x");
        tree_free(g);
        g = d;
    }
    tree_free(g);
    printf("   -> %s\n", ok ? "совпадает с ручным решением" : "НЕ СОВПАДАЕТ");
}

static void task31(void) {
    /* примеры редукции и ошибок, потом сверка 21-30 */
    printf("==== 31. ДЕРЕВО ВЫРАЖЕНИЯ С РЕДУКЦИЕЙ И ДИФФЕРЕНЦИРОВАНИЕМ ====\n");
    const char *exprs[] = {
        "x + 0 - 0*y + 1*z/1",
        "2*x^2 + 3*x^2 - x*x",
        "(x + 1)*(x - 1) - x^2",
        "x^0 + y^1 + 2^10 + c_e^1",
        "sin(0) + cos(c_pi) + ln(c_e) + ln(1) + tg(0) + log(y, y)",
        "(sin(x) + x)/(sin(x) + x)",
        "x^2*sin(x) ` x",
        "x^3 ` x ` x",
        "log(x, 2) ` x",
        "#x + ~y",
        "x^",
        "sin x",
        "x ` 2",
    };
    char err[ERR_LEN];
    for (size_t i = 0; i < sizeof(exprs) / sizeof(exprs[0]); i++) {
        Node *e = parse_expr(exprs[i], err);
        printf("  %s => ", exprs[i]);
        if (e == NULL) {
            printf("ошибка: %s\n", err);
            continue;
        }
        tree_print(stdout, e);
        printf("\n");
        tree_free(e);
    }
    printf("\nПроверка заданий 21-30 (первые %d членов):\n", TERMS);
    for (size_t i = 0; i < sizeof(CASES) / sizeof(CASES[0]); i++)
        validate(&CASES[i]);
}

// 32 задание
static void task32(void) {
    /* производные по x, y и z */
    printf("==== 32. ЧАСТНАЯ ПРОИЗВОДНАЯ ПО ЗАДАННОЙ ПЕРЕМЕННОЙ ====\n");
    const char *exprs[] = {"x*y^2 + sin(x*y)", "x^y", "ln(x^2 + y^2)",
                           "tg(x)/ctg(y)"};
    const char *vars[] = {"x", "y", "z"};
    char err[ERR_LEN];
    for (size_t i = 0; i < sizeof(exprs) / sizeof(exprs[0]); i++) {
        Node *e = parse_expr(exprs[i], err);
        if (e == NULL) {
            printf("  ошибка: %s\n", err);
            continue;
        }
        show("  f = ", e);
        for (int v = 0; v < 3; v++) {
            Node *d = diff(e, vars[v]);
            printf("    df/d%s = ", vars[v]);
            if (d == NULL)
                printf("не хватает памяти");
            else
                tree_print(stdout, d);
            printf("\n");
            tree_free(d);
        }
        tree_free(e);
    }
}

// 33
static void task33(void) {
    /* вычисление и разная реакция на ошибки */
    printf("==== 33. ЗНАЧЕНИЕ ВЫРАЖЕНИЯ, ПЕРЕМЕННЫЕ В TRIE ====\n");
    Trie *vars = trie_new();
    if (!trie_set(vars, "x", 2) || !trie_set(vars, "xy", 0.5) ||
        !trie_set(vars, "y", 3)) {
        printf("  не хватает памяти\n");
        trie_free(vars);
        return;
    }
    printf("  trie: x = 2, xy = 0.5, y = 3\n");
    const char *exprs[] = {"x^2 + xy*y",  "sin(c_pi/x) + log(y^2, y)",
                           "1/(x - 2)",   "ln(xy - y)",
                           "tg(c_pi/x)",  "x*z + w"};
    char err[ERR_LEN];
    for (size_t i = 0; i < sizeof(exprs) / sizeof(exprs[0]); i++) {
        Node *e = parse_expr(exprs[i], err);
        printf("  %s = ", exprs[i]);
        if (e == NULL) {
            printf("ошибка: %s\n", err);
            continue;
        }
        double v;
        char missing[NAME_LEN];
        EvalStatus st = eval(e, vars, &v, missing);
        // вызывающий код сам решает, что делать с ошибкой
        while (st == EVAL_NO_VAR) {
            printf("[нет %s, подставляем 1] ", missing);
            if (!trie_set(vars, missing, 1))
                break;
            st = eval(e, vars, &v, missing);
        }
        if (st == EVAL_OK)
            printf("%.10g\n", v);
        else
            printf("ошибка: %s\n", eval_status_str(st));
        tree_free(e);
    }
    trie_free(vars);
}

// 34, 35 задания с дзетой
static void task34(void) {
    /* сверка с точными значениями, k = 7 должен дать ошибку */
    printf("==== 34. ZETA(2K) ЧЕРЕЗ ЧИСЛА БЕРНУЛЛИ ИЗ ЭПФ x/(e^x - 1) ====\n");
    const double exact[] = {1.0 / 6, 1.0 / 90, 1.0 / 945, 1.0 / 9450, 1.0 / 93555,
                            691.0 / 638512875};
    for (int k = 1; k <= ZETA_K_MAX + 1; k++) {
        double z, b;
        ZetaStatus st = zeta_even(k, LIMIT_EPS, &z, &b);
        if (st == ZETA_BAD_ARG) {
            printf("  k = %d: ошибка, допустимо 1 <= k <= %d (дальше не хватает "
                   "точности double)\n",
                   k, ZETA_K_MAX);
        } else if (st == ZETA_NO_MEM) {
            printf("  k = %d: не хватает памяти\n", k);
        } else if (st == ZETA_FAIL) {
            printf("  k = %d: ошибка вычисления предела\n", k);
        } else {
            double ref = exact[k - 1] * pow(3.14159265358979323846, 2 * k);
            printf("  k = %d: B_%d = %.15g, zeta(%d) = %.15f (точно %.15f)\n", k,
                   2 * k, b, 2 * k, z, ref);
        }
    }
}

static void task35(void) {
    /* zeta(3) при разных eps */
    printf("==== 35. ZETA(3) ЧЕРЕЗ ГАРМОНИЧЕСКИЕ ЧИСЛА ИЗ ОПФ -ln(1-x)/(1-x) ====\n");
    const double eps[] = {1e-2, 1e-3, 1e-4, 1e-5};
    const double exact = 1.2020569031595942;
    for (int i = 0; i < 4; i++) {
        double z;
        long n;
        if (zeta3(eps[i], &z, &n) != ZETA_OK) {
            printf("  eps = %g: ошибка\n", eps[i]);
            continue;
        }
        printf("  eps = %g, слагаемых %ld, zeta(3) = %.10f, |ошибка| = %.2e\n",
               eps[i], n, z, fabs(z - exact));
    }
}

int main(int argc, char **argv) {
    /* без аргумента все задачи, иначе одна */
    int task = argc > 1 ? atoi(argv[1]) : 0;
    // массив указателей на функции задач
    void (*tasks[])(void) = {task31, task32, task33, task34, task35};
    if (task != 0 && (task < 31 || task > 35)) {
        printf("использование: %s [31..35]\n", argv[0]);
        return 1;
    }
    for (int t = 31; t <= 35; t++) {
        if (task == 0 || task == t) {
            tasks[t - 31]();
            printf("\n");
        }
    }
    return 0;
}
