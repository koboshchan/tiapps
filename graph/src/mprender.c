#include "mprender.h"
#include <fileioc.h>
#include <ti/screen.h>
#include <string.h>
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
static const Mp *M;
static int curx,curmid,cursmall,curhas,curend,curscroll;
static int ox0,dry;
static uint16_t sc_code[8];static unsigned sc_len[8];static const char *sc_str[8];static uint8_t sc_n;
static void px(int x,int y){ if(!dry&&x>=VX&&x<VX+VW&&y>=VY&&y<VY+VH)vram[y*320+x]=0; }
static void rect(int x,int y,int w,int h){int i,j;if(dry)return;for(j=0;j<h;j++)for(i=0;i<w;i++)px(x+i,y+j);}
static int adv(int small){return small?8:12;}
static const char *spell0(uint16_t code,unsigned *len){
 uint8_t b[2];void *p=b;unsigned k=0;
 if(code>255){b[0]=code>>8;b[1]=code&255;}else{b[0]=code;b[1]=0;}
 {char *s=ti_GetTokenString(&p,NULL,&k);*len=k;return s;}
}
static const char *spell(uint16_t code,unsigned *len){
 uint8_t i;static char buf[8][12];
 for(i=0;i<sc_n;i++)if(sc_code[i]==code){*len=sc_len[i];return sc_str[i];}
 {const char *r=spell0(code,len);
  if(*len<12&&sc_n<8){memcpy(buf[sc_n],r,*len);buf[sc_n][*len]=0;sc_code[sc_n]=code;sc_len[sc_n]=*len;sc_str[sc_n]=buf[sc_n];return sc_str[sc_n++];}
  return r;}
}
static bool active(uint8_t owner,uint8_t slot){
 uint8_t a=M->cur_after;
 return M->cur_owner==owner&&M->cur_slot==slot&&(a?M->n[a].next==0:mp_head(M,owner,slot)==0);
}
static Box lbox(uint8_t owner,uint8_t slot,int small);
static Box nbox(uint8_t x,int small){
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
static Box lbox(uint8_t owner,uint8_t slot,int small){
 Box b={0,small?4:6,small?6:8};uint8_t x;int cnt=0;
 for(x=mp_head(M,owner,slot);x;x=M->n[x].next){
  Box k=nbox(x,small);b.w+=k.w;if(k.u>b.u)b.u=k.u;if(k.d>b.d)b.d=k.d;cnt++;
 }
 if(!cnt)b.w=active(owner,slot)?12:8;
 else if(active(owner,slot))b.w+=small?11:12;
 return b;
}
#define GC 40
static struct{char ch;uint8_t small,used;uint16_t row[14];}gc[GC];
static uint8_t gc_n;
static void glyphs(const char *s,unsigned l,int x,int mid,int small){
 unsigned i;char t[2]={0,0};
 if(dry)return;
 for(i=0;i<l;i++){
  int gx=x+i*adv(small),gy=small?mid-4-SMALL_Y:mid-6,r,c,k;
  if(gx<VX||gx+adv(small)>VX+VW||gy+(small?SMALL_Y:0)<VY||gy+14>VY+VH)continue;
  for(k=0;k<gc_n;k++)if(gc[k].ch==s[i]&&gc[k].small==small)break;
  if(k<gc_n){
   for(r=0;r<14;r++){uint16_t m=gc[k].row[r];if(m)for(c=0;c<12;c++)if(m&(1<<c))vram[(gy+r)*320+gx+c]=0;}
   continue;
  }
  {int clean=1;if(gc_n<GC)for(r=0;r<14&&clean;r++)for(c=0;c<12;c++)if(vram[(gy+r)*320+gx+c]!=0xFFFF){clean=0;break;}
  os_FontSelect(small?os_SmallFont:os_LargeFont);
  t[0]=s[i];os_FontDrawText(t,gx,gy);
  if(clean&&gc_n<GC){
   gc[gc_n].ch=s[i];gc[gc_n].small=small;
   for(r=0;r<14;r++){uint16_t m=0;for(c=0;c<12;c++)if(vram[(gy+r)*320+gx+c]!=0xFFFF)m|=1<<c;gc[gc_n].row[r]=m;}
   gc_n++;
  }}
 }
}
static void dlist(uint8_t owner,uint8_t slot,int x,int mid,int small){
 uint8_t n;int cnt=0;
 if(M->cur_owner==owner&&M->cur_slot==slot&&!M->cur_after){curx=x;curmid=mid;cursmall=small;curhas=1;}
 for(n=mp_head(M,owner,slot);n;n=M->n[n].next){
  const MpNode *k=&M->n[n];Box b=nbox(n,small);cnt++;
  if(k->type==MP_CHAR){unsigned l;const char *s=spell(k->code,&l);glyphs(s,l,x,mid,small);}
  else if(k->type==MP_FRAC){
   Box a=lbox(n,0,1),c=lbox(n,1,1);int w=b.w-FLEAD-FTRAIL(small),bx=x+FLEAD;
   rect(bx,mid,w,2);
   dlist(n,0,bx+1+(w-2-a.w)/2,mid-2-a.d,1);
   dlist(n,1,bx+1+(w-2-c.w)/2,mid+4+c.u,1);
  }else if(k->type==MP_POW){
   Box e=lbox(n,0,1);dlist(n,0,x,mid-2-e.d,1);
  }else{
   Box c=lbox(n,0,small);int top=mid-b.u;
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
   for(i=0;i<hw;i+=2){px(x+i,y0);px(x+i,y0+hh-1);}
   for(i=0;i<hh;i+=2){px(x,y0+i);px(x+hw-1,y0+i);}}
  (void)w;
 }
}
void mp_render(const Mp *m,bool insert){
 Box r;int mid,sx=0,sy=0;
 M=m;curhas=0;curend=0;sc_n=0;
 r=lbox(0,0,0);
 mid=VY+r.u;
 dry=1;dlist(0,0,VX,mid,0);dry=0;
 if(curhas){
  int top=curmid-(cursmall?4:6),bot=curmid+(cursmall?6:8);
  if(curx+14>VX+VW)sx=curx+14-(VX+VW);
  if(top<VY)sy=VY-top;else if(bot>VY+VH)sy=VY+VH-bot;
 }
 dlist(0,0,VX-sx,mid+sy,0);
 if(curhas){
  int cw=cursmall?8:12,ch=cursmall?10:14,cy=curmid-(cursmall?4:6);
  const MpNode *under;uint8_t nx=m->cur_after?m->n[m->cur_after].next:mp_head(m,m->cur_owner,m->cur_slot);
  under=nx?&m->n[nx]:0;
  if(insert)rect(curx,cy+ch-2,cw,2);
  else if(under&&under->type==MP_CHAR){int i,j,w=cw-2;for(j=0;j<ch;j++)for(i=0;i<w;i++){int X=curx+i,Y=cy+j;if(X>=VX&&X<VX+VW&&Y>=VY&&Y<VY+VH)vram[Y*320+X]^=0xFFFF;}}
  else if(m->cur_owner&&m->cur_after){int j;for(j=0;j<ch;j++)rect(curx,cy+j,(j<ch/2?j:ch-1-j)/2+1,1);}
  else rect(curx,cy,cw-2,ch);
 }
}
