#ifndef SOLVE_H
#define SOLVE_H
#include "expr.h"
#define MAX_ROOTS 24
typedef struct { float x[MAX_ROOTS],coef[4]; int count,degree; bool truncated,cancelled,identity; } Roots;
typedef bool (*SolveProgress)(int step,int total);
void solve_roots(const Expr *e,float vars[26],int variable,float lo,float hi,Roots *out,SolveProgress progress);
/* Return 1 unique, 0 infinite, -1 inconsistent; matrix is not modified. */
int solve_linear(const float in[3][4],int n,float result[3]);
#endif
