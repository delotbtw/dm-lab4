#ifndef ZETA_H
#define ZETA_H

// дальше k = 6 не хватает точности double, катастрофическое сокращение
#define ZETA_K_MAX 6

typedef enum { ZETA_OK, ZETA_BAD_ARG, ZETA_FAIL, ZETA_NO_MEM } ZetaStatus;

// zeta(2k) по формуле Эйлера, B_2k из ЭПФ x/(e**x - 1); eps это порог нуля
ZetaStatus zeta_even(int k, double eps, double *zeta, double *bernoulli);

// zeta(3) с точностью eps, в terms число слагаемых
ZetaStatus zeta3(double eps, double *zeta, long *terms);

#endif
