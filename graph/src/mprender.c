#include "mprender.h"
#include <fileioc.h>
#include <ti/screen.h>
#include <string.h>
#include <time.h>
/* Geometry measured from native 2D layout. Small font: advance 8, ink top = draw y + 2. */
#define VX 2
#define VY 37
#define VW 311
#define VH 187
#define SMALL_Y 2
#define FLEAD 3
#define FTRAIL(sm) 3
typedef struct { int w,u,d; } Box; /* u rows above mid, d rows from mid down (inclusive) */
static uint16_t *const vram=(uint16_t*)0xD40000;
/* Build a monochrome frame in ordinary RAM, then touch only changed LCD pixels.
 * A second 16-bit LCD frame will not fit in the app's available memory. */
static uint8_t ink[VH][40],shown[VH][40];
/* Expand an altered interior byte with one short LCD copy rather than eight
 * conditional per-pixel writes. Border bytes still preserve outside pixels. */
static uint16_t lcd_bytes[256][8];
static void pixel_color(int x,int y,bool black){
 if(x>=VX&&x<VX+VW&&y>=VY&&y<VY+VH){
  uint8_t mask=0x80>>(x&7);
  if(black)ink[y-VY][x>>3]|=mask;else ink[y-VY][x>>3]&=~mask;
 }
}
static int old_x0=VX,old_y0=VY,old_x1=VX,old_y1=VY;
static int painted_x0,painted_y0,painted_x1,painted_y1;
static void mark_rect(int x,int y,int w,int h){
 int right=x+w,bottom=y+h;
 if(x<VX)x=VX;if(y<VY)y=VY;
 if(right>VX+VW)right=VX+VW;if(bottom>VY+VH)bottom=VY+VH;
 if(x>=right||y>=bottom)return;
 if(x<painted_x0)painted_x0=x;if(y<painted_y0)painted_y0=y;
 if(right>painted_x1)painted_x1=right;if(bottom>painted_y1)painted_y1=bottom;
}
void mp_reset_frame(void){old_x0=old_x1=VX;old_y0=old_y1=VY;memset(shown,0,sizeof shown);}
static void commit_ink(int x0,int y0,int x1,int y1){
 int x,y,xx0=x0,yy0=y0,xx1=x1,yy1=y1;
 if(old_x0<x0)x0=old_x0;if(old_y0<y0)y0=old_y0;
 if(old_x1>x1)x1=old_x1;if(old_y1>y1)y1=old_y1;
 old_x0=xx0;old_y0=yy0;old_x1=xx1;old_y1=yy1;
 if(x0<VX)x0=VX;if(y0<VY)y0=VY;
 if(x1>VX+VW)x1=VX+VW;if(y1>VY+VH)y1=VY+VH;
 for(y=y0-VY;y<y1-VY;y++)for(x=x0/8;x<(x1+7)/8;x++){
  uint8_t now=ink[y][x],changed=shown[y][x]^now,mask;
  uint16_t *dst;
  if(x==0)changed&=0x3F;
  if(x==39)changed&=0x80;
  if(!changed)continue;
  dst=vram+(y+VY)*320+x*8;
  if(x>0&&x<39)memcpy(dst,lcd_bytes[now],sizeof lcd_bytes[0]);
  else for(mask=0x80;mask;mask>>=1,dst++)if(changed&mask)*dst=(now&mask)?0:0xFFFF;
  shown[y][x]=now;
 }
}
static const Mp *M;
static int curx,curmid,cursmall,curhas,curend;
static int dry;
static uint8_t sc_index[256];
static uint16_t sc_code[96];static unsigned sc_len[96];static const char *sc_str[96];static uint8_t sc_n;
static void px(int x,int y){ if(!dry&&x>=VX&&x<VX+VW&&y>=VY&&y<VY+VH)pixel_color(x,y,true); }
static void rect(int x,int y,int w,int h){int i,j;if(dry)return;mark_rect(x,y,w,h);for(j=0;j<h;j++)for(i=0;i<w;i++)px(x+i,y+j);}
static int adv(int small){return small?8:12;}
static const char *spell0(uint16_t code,unsigned *len){
 uint8_t b[2];void *p=b;unsigned k=0;
 if(code>255){b[0]=code>>8;b[1]=code&255;}else{b[0]=code;b[1]=0;}
 {char *s=ti_GetTokenString(&p,NULL,&k);*len=k;return s;}
}
/* Token spellings are immutable during a run. Keep the bounded cache across
 * redraws, avoiding repeated OS detokenization for every keypress. */
static const char *spell(uint16_t code,unsigned *len){
 uint8_t i;static char buf[96][12];
 if(code<256){i=sc_index[code];if(i){*len=sc_len[i-1];return sc_str[i-1];}}
 else for(i=0;i<sc_n;i++)if(sc_code[i]==code){*len=sc_len[i];return sc_str[i];}
 {const char *r=spell0(code,len);
  if(*len<12&&sc_n<96){memcpy(buf[sc_n],r,*len);buf[sc_n][*len]=0;sc_code[sc_n]=code;sc_len[sc_n]=*len;sc_str[sc_n]=buf[sc_n];if(code<256)sc_index[code]=sc_n+1;return sc_str[sc_n++];}
  return r;}
}
static bool active(uint8_t owner,uint8_t slot){
 uint8_t a=M->cur_after;
 return M->cur_owner==owner&&M->cur_slot==slot&&(a?M->n[a].next==0:mp_head(M,owner,slot)==0);
}
static Box lbox(uint8_t owner,uint8_t slot,int small);
static Box nbox(uint8_t x,int small);
static Box box_cache[MP_NODES+1][2];
static uint8_t box_valid[MP_NODES+1][2];
static Box compute_box(uint8_t x,int small){
 Box b={0,0,0};const MpNode *n=&M->n[x];
 if(n->type==MP_CHAR){unsigned l;spell(n->code,&l);b.w=l*adv(small);b.u=small?4:6;b.d=small?6:8;}
 else if(n->type==MP_FRAC){
  Box a=lbox(x,0,1),c=lbox(x,1,1);
  b.w=(a.w>c.w?a.w:c.w)+2+FLEAD+FTRAIL(small);b.u=a.u+a.d+2;b.d=4+c.u+c.d;
  if(b.u<12)b.u=12;if(b.d<14)b.d=14;
 }else if(n->type==MP_POW){
  Box e=lbox(x,0,1);b.w=e.w;b.u=2+e.d+e.u;b.d=0;
 }else{
  Box c=lbox(x,0,small);b.w=12+c.w;b.u=c.u+4;b.d=c.d+2;
 }
 return b;
}
static Box nbox(uint8_t x,int small){
 if(!box_valid[x][small]){
  box_cache[x][small]=compute_box(x,small);box_valid[x][small]=1;
 }
 return box_cache[x][small];
}
static Box lbox(uint8_t owner,uint8_t slot,int small){
 Box b={0,small?4:6,small?6:8};uint8_t x;int cnt=0;
 for(x=mp_head(M,owner,slot);x;x=M->n[x].next){
  Box k=nbox(x,small);b.w+=k.w;if(k.u>b.u)b.u=k.u;if(k.d>b.d)b.d=k.d;cnt++;
 }
 if(!cnt)b.w=active(owner,slot)?12:8;
 else if(active(owner,slot))b.w+=small?11:12;
 return b;
}
#define GC 192
static struct{char ch;uint8_t small;uint16_t row[14];}gc[GC];
static uint8_t gc_n,gc_index[2][256];
/* Capture a glyph through the public OS API, restoring the small scratch patch
 * immediately. Masks are generated on this calculator, never ROM font assets. */
static void glyph_mask(char ch,int small,uint16_t mask[14]){
 uint16_t saved[14][12];const int gx=304,gy=224;int r,c;char text[2]={ch,0};
 for(r=0;r<14;r++)for(c=0;c<12;c++){
  saved[r][c]=vram[(gy+r)*320+gx+c];vram[(gy+r)*320+gx+c]=0xFFFF;
 }
 os_FontSelect(small?os_SmallFont:os_LargeFont);
 os_FontDrawText(text,gx,gy);
 for(r=0;r<14;r++){mask[r]=0;for(c=0;c<12;c++){
  if(vram[(gy+r)*320+gx+c]!=0xFFFF)mask[r]|=0x8000>>c;
  vram[(gy+r)*320+gx+c]=saved[r][c];
 }}
}
static const uint16_t *glyph_rows(char ch,int small,uint16_t temp[14]){
 uint8_t *slot=&gc_index[small!=0][(uint8_t)ch],k;
 if(*slot)return gc[*slot-1].row;
 if(gc_n<GC){
  k=gc_n++;*slot=k+1;gc[k].ch=ch;gc[k].small=small;
  glyph_mask(ch,small,gc[k].row);return gc[k].row;
 }
 glyph_mask(ch,small,temp);return temp;
}
/* One-time warmup occurs before the editor becomes visible, not during a key.
 * Cache runtime OS glyphs rather than embedding any TI font bitmap. */
void mp_prepare_fonts(void){
 int small,ch,bit;uint16_t temp[14];
 if(gc_n)return;
 for(ch=0;ch<256;ch++)for(bit=0;bit<8;bit++)lcd_bytes[ch][bit]=(ch&(0x80>>bit))?0:0xFFFF;
 for(small=0;small<2;small++){
  for(ch=32;ch<127;ch++)glyph_rows(ch,small,temp);
  glyph_rows((char)0xC4,small,temp);
 }
}
/* Cache the shifted three-byte mask, not just the OS glyph. Variable eZ80
 * shifts in every glyph row dominated long-line repaint time. */
#define PACKED_GLYPHS 64
static uint8_t packed_index[GC][8],packed_next;
static struct {uint8_t glyph,shift,data[14][3];} packed[PACKED_GLYPHS];
static const uint8_t (*packed_rows(uint8_t glyph,unsigned shift,const uint16_t *rows))[3]{
 uint8_t slot=packed_index[glyph][shift];int r;
 if(slot)return packed[slot-1].data;
 slot=packed_next++;
 if(packed_next==PACKED_GLYPHS)packed_next=0;
 if(packed[slot].glyph<GC&&packed_index[packed[slot].glyph][packed[slot].shift]==slot+1)
  packed_index[packed[slot].glyph][packed[slot].shift]=0;
 packed[slot].glyph=glyph;packed[slot].shift=shift;
 for(r=0;r<14;r++){
  uint16_t mask=rows[r];
  packed[slot].data[r][0]=mask>>(8+shift);
  packed[slot].data[r][1]=mask>>shift;
  packed[slot].data[r][2]=shift>4?mask<<(8-shift):0;
 }
 packed_index[glyph][shift]=slot+1;return packed[slot].data;
}
static void glyphs(const char *s,unsigned l,int x,int mid,int small){
 unsigned i;
 if(dry)return;
 for(i=0;i<l;i++){
  int gx=x+i*adv(small),gy=small?mid-4-SMALL_Y:mid-6,r,c;
  uint16_t temp[14];const uint16_t *rows;const uint8_t (*bits)[3]=0;
  if(gx+12<=VX||gx>=VX+VW||gy+14<=VY||gy>=VY+VH)continue;
  mark_rect(gx,gy,12,14);
  rows=glyph_rows(s[i],small,temp);
  if(gx>=VX&&gx+12<=VX+VW&&gc_index[small!=0][(uint8_t)s[i]])
   bits=packed_rows(gc_index[small!=0][(uint8_t)s[i]]-1,gx&7,rows);
  for(r=0;r<14;r++){
   uint16_t m=rows[r];int Y=gy+r;
   if(!m||Y<VY||Y>=VY+VH)continue;
   if(bits){
    uint8_t *dst=&ink[Y-VY][gx>>3];
    dst[0]|=bits[r][0];dst[1]|=bits[r][1];
    if(bits[r][2])dst[2]|=bits[r][2];
   }else for(c=0;c<12;c++)if(m&(0x8000>>c))px(gx+c,Y);
  }
 }
}
static void dlist(uint8_t owner,uint8_t slot,int x,int mid,int small){
 uint8_t n;int cnt=0;
 if(M->cur_owner==owner&&M->cur_slot==slot&&!M->cur_after){curx=x;curmid=mid;cursmall=small;curhas=1;}
 for(n=mp_head(M,owner,slot);n;n=M->n[n].next){
  const MpNode *k=&M->n[n];Box b=nbox(n,small);cnt++;
  if(k->type==MP_CHAR){if(!dry){unsigned l;const char *s=spell(k->code,&l);glyphs(s,l,x,mid,small);}}
  else if(k->type==MP_FRAC){
   Box a=lbox(n,0,1),c=lbox(n,1,1);int w=b.w-FLEAD-FTRAIL(small),bx=x+FLEAD;
   rect(bx,mid,w,2);
   dlist(n,0,bx+1+(w-2-a.w)/2,mid-2-a.d,1);
   dlist(n,1,bx+1+(w-2-c.w)/2,mid+4+c.u,1);
  }else if(k->type==MP_POW){
   Box e=lbox(n,0,1);dlist(n,0,x,mid-2-e.d,1);
  }else{
   int top=mid-b.u;
   rect(x+5,top,b.w-6,2);rect(x+5,top,2,b.u+b.d);
   {static const uint8_t hook[][3]={{0,3,1},{0,4,2},{0,5,3},{1,6,5},{2,7,4},{3,8,3}};
    unsigned hi;for(hi=0;hi<sizeof hook/sizeof hook[0];hi++)rect(x+1+hook[hi][0],mid+hook[hi][1],hook[hi][2],1);}
   dlist(n,0,x+10,mid,small);
  }
  if(M->cur_owner==owner&&M->cur_slot==slot&&M->cur_after==n){curx=x+b.w;curmid=mid;cursmall=small;curhas=1;curend=M->n[n].next==0;}
  x+=b.w;
 }
 if(!cnt){
  /* empty list hole */
  int w=lbox(owner,slot,small).w;
  if(owner){int hw=small?8:10,hh=small?10:14,y0=mid-(small?4:6),i;
   if(!dry)mark_rect(x,y0,hw,hh);
   for(i=0;i<hw;i+=2){px(x+i,y0);px(x+i,y0+hh-1);}
   for(i=0;i<hh;i+=2){px(x,y0+i);px(x+hw-1,y0+i);}}
  (void)w;
 }
}
static uint8_t cursor_under[14][12];
static int cursor_x,cursor_y,cursor_w,cursor_h;
static bool cursor_insert,cursor_leaf,cursor_visible;
static clock_t cursor_time;
static bool cursor_black(int x,int y){
 if(cursor_insert)return y>=cursor_h-2;
 if(cursor_leaf){
  static const uint8_t rows[10]={255,255,207,199,195,195,199,207,255,255};
  return (rows[y]&(0x80>>x))!=0;
 }
 return true;
}
static void cursor_show(bool show){
 int x,y;
 for(y=0;y<cursor_h;y++)for(x=0;x<cursor_w;x++){
  int X=cursor_x+x,Y=cursor_y+y;
  bool black=show?cursor_black(x,y):cursor_under[y][x]!=0;
  if(X>=VX&&X<VX+VW&&Y>=VY&&Y<VY+VH)vram[Y*320+X]=black?0:0xFFFF;
 }
 cursor_visible=show;
}
/* Called only from a transient GetCSC hook while this editor waits in GetKey.
 * No OS calls, allocation, text layout, or expression repaint may occur here. */
void mp_cursor_tick(void){
 clock_t now=clock();
 if((clock_t)(now-cursor_time)>=CLOCKS_PER_SEC/3){
  cursor_time=now;cursor_show(!cursor_visible);
 }
}
void mp_cursor_start(void){cursor_time=clock();}
void mp_cursor_stop(void){if(!cursor_visible)cursor_show(true);}
void mp_render(const Mp *m,bool insert){
 Box r;int mid,sx=0,sy=0;
 painted_x0=VX+VW;painted_y0=VY+VH;painted_x1=VX;painted_y1=VY;
 M=m;curhas=0;curend=0;memset(ink,0,sizeof ink);memset(box_valid,0,sizeof box_valid);
 r=lbox(0,0,0);
 mid=VY+r.u;
 dry=1;dlist(0,0,VX,mid,0);dry=0;
 if(curhas){
  int top=curmid-(cursmall?4:6),bot=curmid+(cursmall?6:8);
  if(curx+14>VX+VW)sx=curx+14-(VX+VW);
  if(top<VY)sy=VY-top;else if(bot>VY+VH)sy=VY+VH-bot;
 }
 dlist(0,0,VX-sx,mid+sy,0);
 cursor_w=cursor_h=0;
 if(curhas){
  int i,j;
  cursor_x=curx;cursor_y=curmid-(cursmall?4:6);
  cursor_w=cursmall?8:10;cursor_h=cursmall?10:14;
  mark_rect(cursor_x,cursor_y,cursor_w,cursor_h);
  cursor_insert=insert;cursor_leaf=cursmall&&m->cur_owner&&m->cur_after&&curend;
  for(j=0;j<cursor_h;j++)for(i=0;i<cursor_w;i++){
   int X=cursor_x+i,Y=cursor_y+j;
   cursor_under[j][i]=X>=VX&&X<VX+VW&&Y>=VY&&Y<VY+VH?
    (ink[Y-VY][X>>3]&(0x80>>(X&7)))!=0:0;
   pixel_color(X,Y,cursor_black(i,j));
  }
  cursor_visible=true;cursor_time=clock();
 }
 /* Layout extents do not include every radical hook or glyph descent. */
 commit_ink(painted_x0,painted_y0,painted_x1,painted_y1);
}
