/* Host-only deterministic fake glyphs test cache/clipping/delta logic.
 * These are not TI font data and are not native pixel/layout references. */
#define _GNU_SOURCE
#include "../src/mp.h"
#include "../src/mprender.h"
#include "renderer_stubs/ti/screen.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
static uint16_t *const lcd=(uint16_t *)0xD40000;
static uint16_t previous[320*240];
static unsigned state=98123;
static int font;
static unsigned rnd(unsigned n){state=state*1664525u+1013904223u;return (state>>16)%n;}
void os_FontSelect(int f){font=f;}
void os_FontDrawText(const char *s,int x,int y){
 for(;*s;s++,x+=font==os_SmallFont?8:12){
  unsigned code=(unsigned char)*s;int w=font==os_SmallFont?6:10;
  int h=font==os_SmallFont?10:14,dy=font==os_SmallFont?2:0;
  for(int r=0;r<h;r++)for(int c=0;c<w;c++)
   if((code+(r*7)^((unsigned)c*11))&4)
    if(x+c>=0&&x+c<320&&y+dy+r>=0&&y+dy+r<240)
     lcd[(y+dy+r)*320+x+c]=0;
 }
}
char *ti_GetTokenString(void **p,uint8_t *token_len,unsigned *len){
 static char text[2];text[0]=*(const unsigned char *)*p;text[1]=0;
 *p=(unsigned char *)*p+1;if(token_len)*token_len=1;*len=1;return text;
}
static void clear_view(void){
 for(int y=37;y<224;y++)for(int x=2;x<313;x++)lcd[y*320+x]=0xffff;
}
static void check_frame(Mp *m,int ins,unsigned step){
 mp_render(m,ins);
 memcpy(previous,lcd,sizeof previous);
 clear_view();mp_reset_frame();mp_render(m,ins);
 if(memcmp(previous,lcd,sizeof previous)){
  for(unsigned i=0;i<320*240;i++)if(previous[i]!=lcd[i]){
   fprintf(stderr,"frame %u differs at %u,%u\n",step,i%320,i/320);break;
  }
  abort();
 }
}
int main(void){
 void *memory=mmap((void *)lcd,320*240*2,PROT_READ|PROT_WRITE,
                  MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
 assert(memory==(void *)lcd);
 for(unsigned i=0;i<320*240;i++)lcd[i]=(uint16_t)(i*17+3);
 memcpy(previous,lcd,sizeof previous);mp_prepare_fonts();
 assert(!memcmp(previous,lcd,sizeof previous));
 Mp m;mp_init(&m);clear_view();mp_reset_frame();
 /* Fill and pan long lines with changing glyph/shift pairs, then force eviction. */
 unsigned checks=0;
 for(int k=0;k<96;k++){mp_insert_token(&m,'0'+k%10);check_frame(&m,k%2,checks++);}
 for(int k=0;k<180;k++){if(k<90)mp_left(&m);else mp_right(&m);check_frame(&m,0,checks++);}
 for(int k=0;k<5000;k++){
  switch(rnd(17)){
   case 0:mp_left(&m);break;case 1:mp_right(&m);break;
   case 2:mp_up(&m);break;case 3:mp_down(&m);break;
   case 4:mp_insert_div(&m);break;case 5:mp_insert_pow(&m);break;
   case 6:mp_insert_sqrt(&m);break;case 7:mp_delete(&m);break;
   case 8:mp_clear_key(&m);break;case 9:mp_insert_frac(&m);break;
   default:mp_insert_token(&m,"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"[rnd(36)]);break;
  }
  check_frame(&m,rnd(2),checks++);
 }
 printf("%u incremental/full redraws and font scratch preservation passed\n",checks);
 munmap(memory,320*240*2);
}
