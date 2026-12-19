#ifndef DIFF_H
#define DIFF_H

#include "tree.h"

/* редуцированное дерево частной производной de/dvar; e не меняется */
Node *diff(const Node *e, const char *var);

#endif
