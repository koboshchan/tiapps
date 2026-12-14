#ifndef MP_H
#define MP_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
/* Bounded 2D expression model (MathPrint-style). Fixed arena, no heap. */
#define MP_NODES 96
#define MP_DEPTH 6
#define MP_FRAC_NEST 4
enum { MP_CHAR=1, MP_FRAC, MP_POW, MP_SQRT };
typedef struct { uint8_t type,next,prev,owner,slot,head0,head1; uint16_t code; } MpNode;
typedef struct {
 MpNode n[MP_NODES+1]; /* index 0 is nil */
 uint8_t root,used; uint8_t free_count;
 uint8_t cur_owner,cur_slot,cur_after; /* cursor: in list (owner,slot), after node (0 = list start) */
} Mp;
void mp_init(Mp *m);
/* tokens are TI-OS tokens as used by tokens.c. false = unsupported/too large, model left empty */
bool mp_load(Mp *m,const uint8_t *tok,size_t n);
/* Serialize to TI tokens with fractions as (n)/(d), powers as ^(e). false if holes/overflow. */
bool mp_tokens(const Mp *m,uint8_t *out,size_t *n,size_t cap);
int mp_leaf_open_depth(const Mp *m); /* unmatched openers in cursor leaf before cursor */
bool mp_insert_token(Mp *m,uint16_t code);
bool mp_insert_frac(Mp *m);   /* empty template, cursor in numerator */
bool mp_insert_div(Mp *m);    /* '/' key: grabs previous operand as numerator */
bool mp_insert_pow(Mp *m);
bool mp_insert_sqrt(Mp *m);
void mp_left(Mp *m);void mp_right(Mp *m);void mp_up(Mp *m);void mp_down(Mp *m);
void mp_delete(Mp *m);
void mp_clear(Mp *m);
void mp_clear_key(Mp *m);   /* native CLEAR: empty current leaf first, then everything */
bool mp_overwrite_token(Mp *m,uint16_t code); /* default native mode replaces the next leaf */
bool mp_has_holes(const Mp *m);
bool mp_empty(const Mp *m);
uint8_t mp_head(const Mp *m,uint8_t owner,uint8_t slot); /* first node of list (owner,slot); owner 0 = root */
int mp_nodes_used(const Mp *m);
#endif
