#include "native.h"
#include "ui.h"
#include "expr.h"
#include <fileioc.h>
#include <ti/screen.h>
#include <ti/getkey.h>
#include <ti/flags.h>
#include <ti/vars.h>
#include <stdio.h>
#ifdef NATIVE_DEBUG
#undef NDEBUG
#include <debug.h>
#endif
#include <string.h>
extern uint24_t native_read_key(void);
uint8_t native_last_os_key=0;
#ifdef NATIVE_DEBUG
static uint24_t last_native_key;
#endif
static uint8_t accepted[TOKEN_CAP];static size_t accepted_size;
static void y_name(int index,char name[3]){name[0]=0x5e;name[1]=0x10+index;name[2]=0;}
bool native_load_y(int i,char *s,size_t cap){
 char name[3];equ_t *e;y_name(i,name);e=os_GetEquationData(name,NULL);
 if(!e){s[0]=0;return true;}
 s[0]=0;return e->len<=TOKEN_CAP&&tokens_decode((uint8_t*)e->data,e->len,s,cap);
}
bool native_save_y(int i){
 struct {uint16_t size;uint8_t data[TOKEN_CAP];} e;char name[3];equ_t *saved;
 y_name(i,name);e.size=accepted_size;memcpy(e.data,accepted,accepted_size);
 /* Verify actual bytes. Some OS versions leave a nonzero HL on success. */
 os_CreateEquation(name,(equ_t*)&e);
 saved=os_GetEquationData(name,NULL);
 return saved&&saved->len==accepted_size&&!memcmp(saved->data,accepted,accepted_size);
}
static size_t previous(const uint8_t *s,size_t n,size_t pos){
 size_t at=0,last=0,w;while(at<pos&&(w=token_width(s+at,n-at))){last=at;at+=w;}return last;
}
static unsigned int columns(const uint8_t *s,size_t n){
 size_t at=0;unsigned int count=0,k;void *p;
 while(at<n){p=(void*)(s+at);ti_GetTokenString(&p,NULL,&k);count+=k;at=(uint8_t*)p-s;}
 return count;
}
static void editor_draw(const char *title,const uint8_t *s,size_t n,size_t pos,const char *err,bool insert){
 size_t at=0;unsigned int col=columns(s,pos),skip=0,shown=0,k;void *p;char *spell;
 /* Keep the viewport aligned to whole TI tokens, including multi-char names. */
 while(at<pos&&col-skip>76){p=(void*)(s+at);ti_GetTokenString(&p,NULL,&k);skip+=k;at=(uint8_t*)p-s;}
 at=0;
 os_ClrHomeFull();os_SetCursorPos(0,0);os_PutStrFull(title);
 os_SetCursorPos(1,0);
 os_PutStrFull("ENTER save  2nd MODE back");os_SetCursorPos(2,0);
 os_PutStrFull(insert?"DEL erase  CLEAR empty":"OVR  2nd DEL insert");
 os_SetCursorPos(4,0);
 while(at<n){
  p=(void*)(s+at);spell=ti_GetTokenString(&p,NULL,&k);
  if(shown>=skip&&shown+k<=skip+77)os_PutStrFull(spell);
  shown+=k;at=(uint8_t*)p-s;
 }

#ifdef NATIVE_DEBUG
 {char debug[24];sprintf(debug,"key %06lX OS %02X",(unsigned long)last_native_key,native_last_os_key);os_SetCursorPos(8,0);os_PutStrFull(debug);}
#endif
 os_SetCursorPos(7,0);os_PutStrFull(err&&err[0]?err:"TI tokens / Classic");
 col-=skip;os_SetCursorPos(4+col/26,col%26);
}
bool native_edit(const char *title,char *value,int max){
 uint8_t input[TOKEN_CAP];size_t n=0,pos,w;bool ok=false,insert=true;
 char converted[EXPR_TEXT+1],err[50]="";Expr e;
 uint8_t flags[5];int i;
 /* Keep all live BSS outside the OS pixel/text/menu shadows in the linker.
  * Full 2D MathPrint editor context is not entered or imitated here. */
 if(!tokens_encode(value,input,&n,sizeof(input)))n=0;
 pos=n;release_keys();ui_end();
 flags[0]=os_GetFlagByte(0x0d);flags[1]=os_GetFlagByte(0x4a);
 flags[2]=os_GetFlagByte(0x4c);flags[3]=os_GetFlagByte(OS_FLAGS_MATHPRINT);
 flags[4]=os_GetFlagByte(OS_FLAGS_SHIFT);
 os_EnableHomeTextBuffer();os_ResetFlagBits((OS_FLAGS_MATHPRINT<<8)|(1<<OS_FLAGS_MATHPRINT_ENABLED));
 os_SetFlagByte(OS_FLAGS_SHIFT,0);
 for(;;){
  uint24_t keycode;uint16_t tok;
  editor_draw(title,input,n,pos,err,insert);
  keycode=native_read_key();tok=keycode&0xffff;
#ifdef NATIVE_DEBUG
  last_native_key=keycode;
#endif
#ifdef NATIVE_DEBUG
  dbg_printf("NK %06lX n=%u pos=%u\n",(unsigned long)keycode,n,pos);
#endif
  if(keycode<0x10000){
   if(tok==k_Quit)break;
   if(tok==k_Enter){
    if(n&&(!tokens_decode(input,n,converted,sizeof(converted))||(int)strlen(converted)>max||!expr_compile(&e,converted))){strcpy(err,"Invalid / unsupported math");continue;}
    if(n)strcpy(value,converted);else value[0]=0;
    memcpy(accepted,input,n);accepted_size=n;ok=true;break;
   }
   if(tok==k_Left&&pos)pos=previous(input,n,pos);
   if(tok==k_Right&&pos<n)pos+=token_width(input+pos,n-pos);
   if(tok==k_Up||tok==k_BOL)pos=0;
   if(tok==k_Down||tok==k_EOL)pos=n;
   if(tok==k_Clear){n=pos=0;err[0]=0;}
   if(tok==k_Ins)insert=!insert;
   if(tok==k_Del&&pos<n){w=token_width(input+pos,n-pos);memmove(input+pos,input+pos+w,n-pos-w);n-=w;err[0]=0;}
   continue;
  }
  if(!tok)continue;
  w=tok>255?2:1;
  {size_t old=!insert&&pos<n?token_width(input+pos,n-pos):0;
   if(n-old+w>sizeof(input)){strcpy(err,"Expression full");continue;}
   if(old){memmove(input+pos,input+pos+old,n-pos-old);n-=old;}
  }
  memmove(input+pos+w,input+pos,n-pos);
  if(w==2)input[pos++]=tok>>8;input[pos++]=tok&255;n+=w;err[0]=0;
 }
 os_DisableCursor();os_ClrTxtShd();
 {const int offsets[5]={0x0d,0x4a,0x4c,OS_FLAGS_MATHPRINT,OS_FLAGS_SHIFT};for(i=0;i<5;i++)os_SetFlagByte(offsets[i],flags[i]);}
 ui_begin();release_keys();return ok;
}
