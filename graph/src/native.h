#ifndef NATIVE_H
#define NATIVE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "tokens.h"
void native_prepare(void);
bool native_edit(const char *title,char *text,int max);
/* Only the last accepted edit may be explicitly saved to a selected Y var. */
bool native_save_y(int index);
bool native_load_y(int index,char *text,size_t cap);
#endif
