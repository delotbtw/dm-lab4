#ifndef SIMPLIFY_H
#define SIMPLIFY_H

#include "tree.h"

// mk_* упрощают сразу и забирают аргументы себе, без памяти дают NULL
Node *mk_add(Node *a, Node *b);
Node *mk_sub(Node *a, Node *b);
Node *mk_neg(Node *a);
Node *mk_mul(Node *a, Node *b);
Node *mk_div(Node *a, Node *b);
Node *mk_inv(Node *a);
Node *mk_pow(Node *a, Node *b);
Node *mk_func(Kind kind, Node *a);
Node *mk_log(Node *a, Node *base);

// общий знаменатель: e = *num / *den, e забирается, без памяти там NULL
void together(Node *e, Node **num, Node **den);

#endif
