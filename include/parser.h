#ifndef PARSER_H
#define PARSER_H

#include "tree.h"

#define ERR_LEN 128

/* строит редуцированное дерево выражения; при ошибке возвращает NULL
   и пишет причину в err */
Node *parse_expr(const char *s, char *err);

#endif
