#ifndef ZETA_H
#define ZETA_H

/* дальше k = 6 точности double не хватает: при вычислении B_2k через
   предел происходит катастрофическое сокращение */
#define ZETA_K_MAX 6

typedef enum { ZETA_OK, ZETA_BAD_ARG, ZETA_FAIL } ZetaStatus;

/* ζ(2k) по формуле Эйлера; B_2k = G^(2k)(0) для ЭПФ G(x) = x/(e^x - 1),
   eps — порог, с которым значения в точке сравниваются с нулём */
ZetaStatus zeta_even(int k, double eps, double *zeta, double *bernoulli);

/* ζ(3) = 1/2 * sum H_n/n^2 с точностью eps; H_n = G^(n)(0)/n! для ОПФ
   G(x) = -ln(1-x)/(1-x); в terms возвращается число слагаемых */
ZetaStatus zeta3(double eps, double *zeta, long *terms);

#endif
