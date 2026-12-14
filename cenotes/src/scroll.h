#ifndef CENOTES_SCROLL_H
#define CENOTES_SCROLL_H
#include <stdint.h>
#include <stdbool.h>
/* clock() uses 32768 Hz on CE. Wrap-safe deadlines, no blocking arrow delay. */
typedef struct { uint32_t since, next; uint8_t keys; } ScrollRepeat;
static uint8_t scroll_repeat(ScrollRepeat *r,uint8_t keys,uint32_t now,bool page) {
    uint32_t held;
    if(!keys){r->keys=0;return 0;}
    if(keys!=r->keys){r->keys=keys;r->since=now;r->next=now;}
    if((int32_t)(now-r->next)<0)return 0;
    held=now-r->since;
    r->next=now+(page?5898:655);
    return page?1:held<13107?4:held<32768?6:10;
}
#endif
