#ifndef DIFF_H
#define DIFF_H

#include "tree.h"

// частная производная по var, сразу редуцированная; e не меняется
Node *diff(const Node *e, const char *var);

#endif
