#ifndef UI_H
#define UI_H
#include <stdbool.h>
#include <stdint.h>
#include <keypadc.h>
#include <time.h>
enum { INK, DARK, MID, LINE, PAPER, WASH, CURVE2, CURVE3, CURVE1, ACCENT };
void ui_begin(void);
void ui_end(void);
void present(void);
void rect(int x,int y,int w,int h,uint8_t color);
void line(int x,int y,int xx,int yy,uint8_t color);
void text(int x,int y,const char *s,uint8_t color);
void chrome(const char *title,const char *right,const char *hint);
void note(const char *title,const char *message);
int key(void);
void release_keys(void);
int held_pixels(void);
int menu(const char *title,const char *const *items,int n,int selection,const char *hint);
bool edit_text(const char *title,char *value,int max);
bool edit(const char *title,char *value,int max);
bool number(const char *title,float *value);
void format(char *out,float value);
#endif
