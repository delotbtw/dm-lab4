#ifndef DIFF_H
#define DIFF_H

#include "tree.h"

// частная производная по var; e не меняется, без памяти NULL
Node *diff(const Node *e, const char *var);

#endif
