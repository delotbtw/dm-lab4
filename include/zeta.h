#ifndef ZETA_H
#define ZETA_H

// дальше k = 6 не хватает точности double, катастрофическое сокращение
#define ZETA_K_MAX 6

typedef enum { ZETA_OK, ZETA_BAD_ARG, ZETA_FAIL } ZetaStatus;

// zeta(2k) по формуле Эйлера, B_2k из ЭПФ x/(e**x - 1); eps это порог нуля
ZetaStatus zeta_even(int k, double eps, double *zeta, double *bernoulli);

// zeta(3) = 1/2 * sum H_n/n**2 с точностью eps, H_n из ОПФ -ln(1-x)/(1-x);
// в terms число слагаемых
ZetaStatus zeta3(double eps, double *zeta, long *terms);

#endif
