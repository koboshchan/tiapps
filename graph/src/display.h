#ifndef CENOTES_DISPLAY_H
#define CENOTES_DISPLAY_H
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#ifndef CENOTES_HOST_TEST
#include <graphx.h>
#include <lcddrvce.h>
/*
 * The physical CE panel scans columns. Row-major input tears diagonally even
 * with GraphX double buffering. Follow CEdev's lcddrvce/column_major example.
 * GraphX still owns palette, VRAM buffers and the synchronized buffer swap.
 */
static void display_begin(void) {
    lcd_Init();
    lcd_SetRamAccessOrder(LCD_MADCTL_DEFAULT ^ LCD_MV);
    lcd_SetColumnAddress(0,239);
    lcd_SetRowAddress(0,319);
    lcd_Cleanup();
}
static void display_end(void) {
    gfx_Wait();
    lcd_Init();
    lcd_SetRamAccessOrder(LCD_MADCTL_DEFAULT);
    lcd_SetColumnAddress(0,319);
    lcd_SetRowAddress(0,239);
    lcd_Cleanup();
}
static void display_present(void) {
    gfx_SwapDraw();
    /* No custom writes or buffer copies until the old front buffer is free. */
    gfx_Wait();
}
#endif

/* Same 320x240 logical coordinates, physical memory order is x*240+y. */
static uint8_t (*display_pixels(void))[240] {
    return (uint8_t (*)[240])(void*)gfx_vbuffer;
}
/* Bounds are established by box() or by fixed-size UI chrome. */
static void display_rect(int x,int y,int w,int h,uint8_t color) {
    uint8_t (*buffer)[240]=display_pixels();
    int c;
    for(c=x;c<x+w;c++)memset(buffer[c]+y,color,h);
}
/* Distinct source/front and destination/back planes. Never shift the front. */
static void display_shift(const uint8_t *front,int top,int bottom,int dy) {
    uint8_t (*buffer)[240]=display_pixels();
    int x,height=bottom-top;
    for(x=0;x<312;x++) {
        const uint8_t *column=front+(unsigned int)x*240;
        if(dy>0)memcpy(buffer[x]+top,column+top+dy,height-dy);
        else memcpy(buffer[x]+top-dy,column+top,height+dy);
    }
}
static uint8_t display_outcode(int x,int y,int top,int bottom) {
    return (x<0?1:x>319?2:0)|(y<top?4:y>=bottom?8:0);
}
/* Clip before rasterizing so even uint16-extreme records take bounded time. */
static void display_line(int x0,int y0,int x1,int y1,int top,int bottom,uint8_t color) {
    uint8_t a=display_outcode(x0,y0,top,bottom),b=display_outcode(x1,y1,top,bottom);
    uint8_t (*buffer)[240]=display_pixels();
    int dx,dy,sx,sy,err;
    while(a|b) {
        uint8_t outside=a?a:b;
        int x,y;
        if(a&b)return;
        if(outside&12) {
            y=outside&4?top:bottom-1;
            x=x0+(int)((int64_t)(x1-x0)*(y-y0)/(y1-y0));
        } else {
            x=outside&1?0:319;
            y=y0+(int)((int64_t)(y1-y0)*(x-x0)/(x1-x0));
        }
        if(outside==a){x0=x;y0=y;a=display_outcode(x,y,top,bottom);}
        else {x1=x;y1=y;b=display_outcode(x,y,top,bottom);}
    }
    dx=x1>x0?x1-x0:x0-x1;dy=y1>y0?y0-y1:y1-y0;
    sx=x0<x1?1:-1;sy=y0<y1?1:-1;err=dx+dy;
    while(true) {
        int e2;
        buffer[x0][y0]=color;
        if(x0==x1&&y0==y1)break;
        e2=2*err;
        if(e2>dy){err+=dy;x0+=sx;}
        if(e2<dx){err+=dx;y0+=sy;}
    }
}
#endif
