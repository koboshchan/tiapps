#ifndef EXPR_H
#define EXPR_H
#include <stdbool.h>
#include <stdint.h>
#define EXPR_MAX 128
#define EXPR_TEXT 120
#define EXPR_STACK 40
enum { E_NUM,E_VAR,E_ADD,E_SUB,E_MUL,E_DIV,E_POW,E_NEG,E_SIN,E_COS,E_TAN,E_SQRT,E_LN,E_LOG,E_ABS,E_EXP,E_SQUARE,E_CUBE,E_ASIN,E_ACOS,E_ATAN,E_CBRT };
typedef struct { uint8_t op,arg; float value; } Instr;
typedef struct { Instr code[EXPR_MAX]; uint8_t count,depth; unsigned int error; } Expr;
bool expr_compile(Expr *e,const char *s);
float expr_eval(const Expr *e,const float vars[26]);
/* Polynomial coefficients ascending, degree at most 3. Other variables fixed. */
int expr_polynomial(const Expr *e,const float vars[26],int variable,float out[4]);
#endif
