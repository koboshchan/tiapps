#ifndef TEST_SCREEN_H
#define TEST_SCREEN_H
enum {os_SmallFont,os_LargeFont};
void os_FontSelect(int font);
void os_FontDrawText(const char *text,int x,int y);
#endif
