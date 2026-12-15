#include "native.h"
#include "ui.h"
#include "expr.h"
#include "mp.h"
#include "mprender.h"
#include <fileioc.h>
#include <ti/screen.h>
#include <ti/error.h>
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
extern void native_cleanup_hook(void);
uint24_t native_saved_csc_hook;
bool native_owns_csc_hook;
bool native_menu_redraw;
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
static Mp mp;
static bool editor_full;
static bool editor_ins;
static char editor_error[50];
static void editor_draw(const char *title,const char *err,bool insert){
 bool chrome=editor_full||editor_ins!=insert||strcmp(editor_error,err?err:"");
 if(chrome){os_ClrHomeFull();mp_reset_frame();}
 os_SetDrawFGColor(0);os_SetDrawBGColor(0xFFFF);
 os_FontSelect(os_SmallFont);
 if(chrome){
 os_FontDrawText(title,2,24);
 {char st[44];strcpy(st,insert?"INS ":"OVR ");strcat(st,"ENTER save  MODE back  2nd DEL toggle");
  os_FontDrawText(err&&err[0]?err:st,2,227);}
 strcpy(editor_error,err?err:"");editor_ins=insert;editor_full=false;
 }
 mp_render(&mp,insert);
 os_SetCursorPos(9,25);
}
void native_prepare(void){
 os_SetDrawFGColor(0);os_SetDrawBGColor(0xFFFF);mp_prepare_fonts();os_ClrHomeFull();
}
bool native_edit(const char *title,char *value,int max){
 uint8_t input[TOKEN_CAP];size_t n=0;bool ok=false,insert=false,locked=false;
 char converted[EXPR_TEXT+1],err[50]="";Expr e;
 uint8_t flags[5];int i;bool prefill_ok;
 /* Keep all live BSS outside the OS pixel/text/menu shadows in the linker.
  * Full 2D MathPrint editor context is not entered or imitated here. */
 prefill_ok=tokens_encode(value,input,&n,sizeof(input));if(!prefill_ok)n=0;
 release_keys();ui_end();
 flags[0]=os_GetFlagByte(0x0d);flags[1]=os_GetFlagByte(0x4a);
 flags[2]=os_GetFlagByte(0x4c);flags[3]=os_GetFlagByte(OS_FLAGS_MATHPRINT);
 flags[4]=os_GetFlagByte(OS_FLAGS_SHIFT);
 os_EnableHomeTextBuffer();os_ResetFlagBits((OS_FLAGS_MATHPRINT<<8)|(1<<OS_FLAGS_MATHPRINT_ENABLED));
 os_SetFlagByte(OS_FLAGS_SHIFT,0);
  if(!prefill_ok||!mp_load(&mp,input,n)){mp_init(&mp);locked=true;strcpy(err,"Too complex: CLEAR to replace");}
 insert=false;editor_full=true;
 for(;;){
  uint24_t keycode;uint16_t tok;bool okop=true;
  editor_draw(title,err,insert);
  if(os_PushErrorHandler()){
   native_cleanup_hook();strcpy(err,"Input interrupted");editor_full=true;continue;
  }
  keycode=native_read_key();os_PopErrorHandler();tok=keycode&0xffff;
  if(native_menu_redraw)editor_full=true;
  if(!keycode||keycode>=0x20000||native_last_os_key==k_Math||keycode==0x15C02)editor_full=true;
  if(keycode<0x10000){
   if(tok==k_Quit)break;
   if(tok==k_Enter){
    if(locked){strcpy(err,"Too complex: CLEAR to replace");continue;}
    if(mp_has_holes(&mp)){strcpy(err,"Fill the empty boxes");continue;}
    if(!mp_tokens(&mp,input,&n,sizeof(input))){strcpy(err,"Expression too large");continue;}
    if(n&&(!tokens_decode(input,n,converted,sizeof(converted))||(int)strlen(converted)>max||!expr_compile(&e,converted))){strcpy(err,"Invalid / unsupported math");continue;}
    if(n)strcpy(value,converted);else value[0]=0;
    memcpy(accepted,input,n);accepted_size=n;ok=true;break;
   }
   if(tok==k_Left)mp_left(&mp);
   else if(tok==k_Right)mp_right(&mp);
   else if(tok==k_Up)mp_up(&mp);
   else if(tok==k_Down)mp_down(&mp);
   else if(tok==k_Clear){mp_clear_key(&mp);err[0]=0;locked=false;}
   else if(tok==k_Ins)insert=!insert;
   else if(tok==k_Del){mp_delete(&mp);err[0]=0;}
   continue;
  }
  if(keycode>=0x20000||!tok)continue;
  if(tok==0x5C02){ /* FRAC menu: 1 = n/d template */
   if(native_last_os_key==0x8F)okop=mp_insert_div(&mp);else continue;
  }
  else if(tok==0x83)okop=mp_insert_div(&mp);
  else if(tok==0xF0)okop=mp_insert_pow(&mp);
  else if(tok==0xBC)okop=mp_insert_sqrt(&mp);
  else if(tok==0x11&&mp.cur_owner&&mp.n[mp.cur_owner].type!=MP_FRAC&&mp_leaf_open_depth(&mp)==0){
   if(mp.n[mp.cur_after?mp.cur_after:0].next==0||!mp.cur_after)mp_right(&mp);
  }
  else okop=insert?mp_insert_token(&mp,tok):mp_overwrite_token(&mp,tok);
  if(okop)err[0]=0;else strcpy(err,"Expression full");
 }
 os_DisableCursor();os_ClrTxtShd();
 {const int offsets[5]={0x0d,0x4a,0x4c,OS_FLAGS_MATHPRINT,OS_FLAGS_SHIFT};for(i=0;i<5;i++)os_SetFlagByte(offsets[i],flags[i]);}
 ui_begin();release_keys();return ok;
}
