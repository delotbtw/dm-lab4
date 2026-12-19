#ifndef SIMPLIFY_H
#define SIMPLIFY_H

#include "tree.h"

/* Конструкторы сразу возвращают редуцированное дерево.
   Аргументы должны быть уже редуцированы; конструктор забирает их себе
   (освобождает или встраивает в результат). */
Node *mk_add(Node *a, Node *b);
Node *mk_sub(Node *a, Node *b);
Node *mk_neg(Node *a);
Node *mk_mul(Node *a, Node *b);
Node *mk_div(Node *a, Node *b);
Node *mk_inv(Node *a);
Node *mk_pow(Node *a, Node *b);
Node *mk_func(Kind kind, Node *a);
Node *mk_log(Node *a, Node *base);

Node *simplify(Node *e);

/* Приведение к общему знаменателю: e = *num / *den (e забирается). */
void together(Node *e, Node **num, Node **den);

#endif
