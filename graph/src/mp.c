#include "mp.h"
#include <string.h>
static uint8_t *headp(Mp *m,uint8_t owner,uint8_t slot){
 if(!owner)return &m->root;return slot?&m->n[owner].head1:&m->n[owner].head0;
}
static const uint8_t *cheadp(const Mp *m,uint8_t owner,uint8_t slot){return headp((Mp*)m,owner,slot);}
uint8_t mp_head(const Mp *m,uint8_t owner,uint8_t slot){return *cheadp(m,owner,slot);}
void mp_init(Mp *m){memset(m,0,sizeof *m);m->free_count=MP_NODES;}
static uint8_t alloc(Mp *m){
 uint8_t i;for(i=1;i<=MP_NODES;i++)if(!m->n[i].type){memset(&m->n[i],0,sizeof(MpNode));m->n[i].type=0xff;m->free_count--;return i;}
 return 0;
}
static void release(Mp *m,uint8_t i){m->n[i].type=0;m->free_count++;}
static int depth_of(const Mp *m,uint8_t owner){int d=0;while(owner){owner=m->n[owner].owner;d++;}return d;}
static uint8_t nslots(uint8_t t){return t==MP_FRAC?2:1;}
/* link new node x after 'after' in list (owner,slot) */
static void link_after(Mp *m,uint8_t owner,uint8_t slot,uint8_t after,uint8_t x){
 uint8_t *h=headp(m,owner,slot);uint8_t nx=after?m->n[after].next:*h;
 m->n[x].owner=owner;m->n[x].slot=slot;m->n[x].prev=after;m->n[x].next=nx;
 if(nx)m->n[nx].prev=x;if(after)m->n[after].next=x;else *h=x;
}
static void unlink_node(Mp *m,uint8_t x){
 uint8_t *h=headp(m,m->n[x].owner,m->n[x].slot);
 if(m->n[x].prev)m->n[m->n[x].prev].next=m->n[x].next;else *h=m->n[x].next;
 if(m->n[x].next)m->n[m->n[x].next].prev=m->n[x].prev;
}
static void free_tree(Mp *m,uint8_t x){
 uint8_t s,c,nx;
 for(s=0;s<nslots(m->n[x].type);s++)if(m->n[x].type>MP_CHAR)for(c=*headp(m,x,s);c;c=nx){nx=m->n[c].next;free_tree(m,c);}
 release(m,x);
}
void mp_clear(Mp *m){mp_init(m);}
bool mp_empty(const Mp *m){return !m->root;}
int mp_nodes_used(const Mp *m){return MP_NODES-m->free_count;}
static bool is_open_func(uint16_t c){return c==0x10||c==0xb2||(c>=0xbc&&c<=0xc7)||c==0xbf;}

/* Measured native limit: at most MP_FRAC_NEST stacked fraction bars (a fifth template is ignored). */
static int frac_anc(const Mp *m,uint8_t owner){int d=0;while(owner){if(m->n[owner].type==MP_FRAC)d++;owner=m->n[owner].owner;}return d;}
static int frac_height(const Mp *m,uint8_t h){
 int best=0,t;uint8_t s;
 for(;h;h=m->n[h].next)if(m->n[h].type>MP_CHAR)
  for(s=0;s<(m->n[h].type==MP_FRAC?2:1);s++){t=(m->n[h].type==MP_FRAC)+frac_height(m,*cheadp(m,h,s));if(t>best)best=t;}
 return best;
}
bool mp_insert_token(Mp *m,uint16_t code){
 uint8_t x=alloc(m);if(!x)return false;
 m->n[x].type=MP_CHAR;m->n[x].code=code;
 link_after(m,m->cur_owner,m->cur_slot,m->cur_after,x);m->cur_after=x;return true;
}
static bool make_container(Mp *m,uint8_t type,uint8_t *out){
 uint8_t x;
 if(depth_of(m,m->cur_owner)>=MP_DEPTH)return false;
 if(m->free_count<1)return false;
 x=alloc(m);if(!x)return false;m->n[x].type=type;
 link_after(m,m->cur_owner,m->cur_slot,m->cur_after,x);*out=x;return true;
}
bool mp_insert_frac(Mp *m){
 uint8_t x;if(frac_anc(m,m->cur_owner)>=MP_FRAC_NEST)return false;if(!make_container(m,MP_FRAC,&x))return false;
 m->cur_owner=x;m->cur_slot=0;m->cur_after=0;return true;
}
bool mp_insert_pow(Mp *m){
 uint8_t x;if(!make_container(m,MP_POW,&x))return false;
 m->cur_owner=x;m->cur_slot=0;m->cur_after=0;return true;
}
bool mp_insert_sqrt(Mp *m){
 uint8_t x;if(!make_container(m,MP_SQRT,&x))return false;
 m->cur_owner=x;m->cur_slot=0;m->cur_after=0;return true;
}
static bool atomc(uint16_t c){return (c>=0x30&&c<=0x39)||(c>=0x41&&c<=0x5a)||c==0x3a||c==0xac||c==0xbb31;}
/* First node of the operand ending at 'last' (a number, one variable/constant,
 * a bracket or function-call group, or a template), plus any power chain. 0 if none. */
static uint8_t operand_start(const Mp *m,uint8_t last){
 uint8_t x=last,s;
 while(x&&m->n[x].type==MP_POW)x=m->n[x].prev; /* skip power suffixes, base follows */
 if(!x)return 0;
 {const MpNode *k=&m->n[x];
  if(k->type==MP_FRAC||k->type==MP_SQRT)s=x;
  else if(k->code==0x11){
   int d=0;uint8_t y=x;
   for(;y;y=m->n[y].prev){
    if(m->n[y].type!=MP_CHAR)continue;
    if(m->n[y].code==0x11)d++;else if(is_open_func(m->n[y].code))d--;
    if(!d)break;
   }
   if(!y)return 0;
   s=y;
  }
  else if(k->type==MP_CHAR&&atomc(k->code)){
   /* measured native: 2X is captured whole, X*Y captures only Y */
   s=x;while(m->n[s].prev&&m->n[m->n[s].prev].type==MP_CHAR&&atomc(m->n[m->n[s].prev].code))s=m->n[s].prev;
  }
  else return 0;
 }
 return s;
}
static int list_height(const Mp *m,uint8_t h){
 int best=0,t;uint8_t s;
 for(;h;h=m->n[h].next)if(m->n[h].type>MP_CHAR)
  for(s=0;s<(m->n[h].type==MP_FRAC?2:1);s++){t=1+list_height(m,*cheadp(m,h,s));if(t>best)best=t;}
 return best;
}
static uint8_t last_of(const Mp *m,uint8_t owner,uint8_t slot);
bool mp_insert_div(Mp *m){
 uint8_t x,start,c,nx;
 start=operand_start(m,m->cur_after);
 if(!start)return mp_insert_frac(m);
 if(m->free_count<1)return false;
 {int h=0,d=depth_of(m,m->cur_owner);uint8_t c;
  /* tallest grabbed subtree, once reparented one level deeper, must fit */
  for(c=start;;c=m->n[c].next){
   if(m->n[c].type>MP_CHAR){uint8_t s2,hh;if(h<1)h=1;for(s2=0;s2<2;s2++){hh=*cheadp(m,c,s2);if(hh){int t=1+list_height(m,hh);if(t>h)h=t;}}}
   if(c==m->cur_after)break;
  }
  if(d+1+h>MP_DEPTH)return false;
  h=0;for(c=start;;c=m->n[c].next){
   if(m->n[c].type>MP_CHAR){uint8_t s2;int t;for(s2=0;s2<2;s2++){t=(m->n[c].type==MP_FRAC)+(*cheadp(m,c,s2)?frac_height(m,*cheadp(m,c,s2)):0);if(t>h)h=t;}}
   if(c==m->cur_after)break;}
  if(frac_anc(m,m->cur_owner)+1+h>MP_FRAC_NEST)return false;}
 x=alloc(m);m->n[x].type=MP_FRAC;
 {uint8_t owner=m->cur_owner,slot=m->cur_slot,before=m->n[start].prev,last=m->cur_after;
  /* detach run start..last into numerator */
  uint8_t *h=headp(m,owner,slot);
  if(before)m->n[before].next=m->n[last].next;else *h=m->n[last].next;
  if(m->n[last].next)m->n[m->n[last].next].prev=before;
  m->n[x].owner=owner;m->n[x].slot=slot;m->n[x].prev=before;m->n[x].next=m->n[last].next;
  if(before)m->n[before].next=x;else *h=x;
  if(m->n[x].next)m->n[m->n[x].next].prev=x;
  m->n[x].head0=start;m->n[start].prev=0;m->n[last].next=0;
  for(c=start;c;c=nx){nx=m->n[c].next;m->n[c].owner=x;m->n[c].slot=0;}
  /* strip one redundant enclosing paren pair from the numerator */
  {uint8_t a=m->n[x].head0,z=last_of(m,x,0);
   if(a!=z&&m->n[a].type==MP_CHAR&&m->n[a].code==0x10&&m->n[z].type==MP_CHAR&&m->n[z].code==0x11){
    int d=0;uint8_t y;bool wraps=true;
    for(y=a;y;y=m->n[y].next){if(m->n[y].type==MP_CHAR){if(m->n[y].code==0x10)d++;else if(m->n[y].code==0x11)d--;}if(!d&&y!=z){wraps=false;break;}}
    if(wraps&&m->n[a].next!=z){m->n[x].head0=m->n[a].next;m->n[m->n[a].next].prev=0;m->n[m->n[z].prev].next=0;release(m,a);release(m,z);}
   }}
 }
 m->cur_owner=x;m->cur_slot=1;m->cur_after=0;return true;
}
static uint8_t last_of(const Mp *m,uint8_t owner,uint8_t slot){
 uint8_t c=*cheadp(m,owner,slot);while(c&&m->n[c].next)c=m->n[c].next;return c;
}
void mp_left(Mp *m){
 uint8_t a=m->cur_after;
 if(a){
  if(m->n[a].type>MP_CHAR){uint8_t s=nslots(m->n[a].type)-1;m->cur_owner=a;m->cur_slot=s;m->cur_after=last_of(m,a,s);}
  else m->cur_after=m->n[a].prev;
  return;
 }
 if(!m->cur_owner)return;
 if(m->cur_slot>0){m->cur_slot--;m->cur_after=last_of(m,m->cur_owner,m->cur_slot);return;}
 {uint8_t o=m->cur_owner;m->cur_owner=m->n[o].owner;m->cur_slot=m->n[o].slot;m->cur_after=m->n[o].prev;}
}
void mp_right(Mp *m){
 uint8_t nx=m->cur_after?m->n[m->cur_after].next:*headp(m,m->cur_owner,m->cur_slot);
 if(nx){
  if(m->n[nx].type>MP_CHAR){m->cur_owner=nx;m->cur_slot=0;m->cur_after=0;}
  else m->cur_after=nx;
  return;
 }
 if(!m->cur_owner)return;
 if(m->cur_slot+1<nslots(m->n[m->cur_owner].type)){m->cur_slot++;m->cur_after=0;return;}
 {uint8_t o=m->cur_owner;m->cur_owner=m->n[o].owner;m->cur_slot=m->n[o].slot;m->cur_after=o;}
}
/* Measured native: UP bubbles to the nearest enclosing denominator and lands at the end of
 * its numerator; DOWN goes to the beginning of the nearest enclosing numerator's denominator.
 * With no applicable container the key does nothing (native would leave for HISTORY). */
void mp_up(Mp *m){
 uint8_t o=m->cur_owner,sl=m->cur_slot;
 while(o){
  if(m->n[o].type==MP_FRAC&&sl==1){m->cur_owner=o;m->cur_slot=0;m->cur_after=last_of(m,o,0);return;}
  sl=m->n[o].slot;o=m->n[o].owner;
 }
}
void mp_down(Mp *m){
 uint8_t o=m->cur_owner,sl=m->cur_slot;
 while(o){
  if(m->n[o].type==MP_FRAC&&sl==0){m->cur_owner=o;m->cur_slot=1;m->cur_after=0;return;}
  sl=m->n[o].slot;o=m->n[o].owner;
 }
}
static bool all_empty(const Mp *m,uint8_t x){uint8_t s;for(s=0;s<nslots(m->n[x].type);s++)if(*cheadp(m,x,s))return false;return true;}
static void remove_owner(Mp *m){
 uint8_t o=m->cur_owner;m->cur_owner=m->n[o].owner;m->cur_slot=m->n[o].slot;m->cur_after=m->n[o].prev;
 unlink_node(m,o);free_tree(m,o);
}
/* Radical opener removal keeps its contents in place (native: DEL on the opener unwraps). Returns the new first node. */
static uint8_t unwrap_sqrt(Mp *m,uint8_t x){
 uint8_t h=m->n[x].head0,c,last,*lp,pv=m->n[x].prev,nx=m->n[x].next,o=m->n[x].owner,sl=m->n[x].slot;
 if(!h){unlink_node(m,x);release(m,x);return nx;}
 for(c=h,last=h;c;c=m->n[c].next){m->n[c].owner=o;m->n[c].slot=sl;last=c;}
 m->n[h].prev=pv;m->n[last].next=nx;if(nx)m->n[nx].prev=last;
 lp=headp(m,o,sl);if(pv)m->n[pv].next=h;else *lp=h;
 release(m,x);return h;
}
void mp_delete(Mp *m){
 uint8_t nx=m->cur_after?m->n[m->cur_after].next:*headp(m,m->cur_owner,m->cur_slot);
 if(nx){
  if(m->n[nx].type==MP_CHAR){unlink_node(m,nx);release(m,nx);return;}
  if(all_empty(m,nx)){unlink_node(m,nx);free_tree(m,nx);return;}
  if(m->n[nx].type==MP_SQRT){unwrap_sqrt(m,nx);return;}
  m->cur_owner=nx;m->cur_slot=0;m->cur_after=0;return;
 }
 if(m->cur_owner&&m->cur_after&&m->n[m->cur_after].type==MP_CHAR){mp_left(m);return;} /* in template leaf end: first DEL only moves onto previous leaf (measured) */
 if(m->cur_after&&m->n[m->cur_after].type==MP_CHAR){ /* root end: delete previous leaf */
  uint8_t p=m->cur_after;m->cur_after=m->n[p].prev;unlink_node(m,p);release(m,p);return;
 }
 if(m->cur_after){mp_left(m);return;}
 if(m->cur_owner)remove_owner(m); /* empty leaf: native removes the template (empty numerator removes whole fraction) */
}
void mp_clear_key(Mp *m){
 uint8_t c,nx,*h;
 if(m->cur_owner&&*headp(m,m->cur_owner,m->cur_slot)){
  h=headp(m,m->cur_owner,m->cur_slot);
  for(c=*h;c;c=nx){nx=m->n[c].next;free_tree(m,c);}
  *h=0;m->cur_after=0;return;
 }
 mp_clear(m);
}
bool mp_overwrite_token(Mp *m,uint16_t code){
 uint8_t nx=m->cur_after?m->n[m->cur_after].next:*headp(m,m->cur_owner,m->cur_slot);
 if(nx&&m->n[nx].type==MP_CHAR){m->n[nx].code=code;m->cur_after=nx;return true;}
 if(nx&&m->n[nx].type==MP_SQRT&&m->n[nx].head0){unwrap_sqrt(m,nx);if(!mp_insert_token(m,code))return false;return true;}
 return mp_insert_token(m,code);
}
bool mp_has_holes(const Mp *m){
 uint8_t i,s;
 for(i=1;i<=MP_NODES;i++)if(m->n[i].type>MP_CHAR&&m->n[i].type!=0xff)for(s=0;s<nslots(m->n[i].type);s++)if(!*cheadp(m,i,s))return true;
 return false;
}
/* ---------- serialization ---------- */
typedef struct {uint8_t *out;size_t n,cap;bool ok;} W;
static void put(W *w,uint16_t c){
 size_t k=c>255?2:1;if(!w->ok||w->n+k>w->cap){w->ok=false;return;}
 if(c>255)w->out[w->n++]=c>>8;w->out[w->n++]=c&255;
}
static void wlist(const Mp *m,uint8_t x,W *w,int depth);
static void wsub(const Mp *m,uint8_t owner,uint8_t slot,W *w,int depth){
 uint8_t h=*cheadp(m,owner,slot);if(!h||depth>MP_DEPTH+1){w->ok=false;return;}wlist(m,h,w,depth+1);
}
static void wlist(const Mp *m,uint8_t x,W *w,int depth){
 for(;x&&w->ok;x=m->n[x].next){
  const MpNode *k=&m->n[x];
  if(k->type==MP_CHAR)put(w,k->code);
  else if(k->type==MP_FRAC){put(w,0x10);put(w,0x10);wsub(m,x,0,w,depth);put(w,0x11);put(w,0x83);put(w,0x10);wsub(m,x,1,w,depth);put(w,0x11);put(w,0x11);}
  else if(k->type==MP_POW){put(w,0xf0);put(w,0x10);wsub(m,x,0,w,depth);put(w,0x11);}
  else if(k->type==MP_SQRT){put(w,0xbc);wsub(m,x,0,w,depth);put(w,0x11);}
  else w->ok=false;
 }
}
bool mp_tokens(const Mp *m,uint8_t *out,size_t *n,size_t cap){
 W w={out,0,cap,true};wlist(m,m->root,&w,0);if(!w.ok)return false;*n=w.n;return true;
}
/* ---------- load from tokens ---------- */
static size_t tw(const uint8_t *p,size_t n){
 return p[0]==0xbb||p[0]==0xef||p[0]==0x5c||p[0]==0x5d||p[0]==0x5e||p[0]==0x60||p[0]==0x61||p[0]==0x62||p[0]==0x63||p[0]==0x7e?(n>1?2:0):1;
}
typedef struct {uint16_t c[130];int n;} Seq;
static bool seq_from(const uint8_t *tok,size_t n,Seq *s){
 size_t i=0,w;s->n=0;
 while(i<n){w=tw(tok+i,n-i);if(!w||s->n>=130)return false;s->c[s->n++]=w==2?((uint16_t)tok[i]<<8)|tok[i+1]:tok[i];i+=w;}
 return true;
}
static int group_end(const Seq *s,int i,int end){ /* i at an opener ending in '(' ; return index after matching ')' or end */
 int d=0;for(;i<end;i++){uint16_t c=s->c[i];if(is_open_func(c))d++;else if(c==0x11){d--;if(d==0)return i+1;}}
 return end;
}
static int operand_end(const Seq *s,int i,int end){
 int j=i;
 if(j<end&&s->c[j]==0xb0)j++;
 if(j>=end)return j;
 if(is_open_func(s->c[j]))j=group_end(s,j,end);
 else if(s->c[j]==0xbb31||atomc(s->c[j])){while(j<end&&(atomc(s->c[j])||s->c[j]==0xbb31))j++;}
 else return i;
 while(j<end){
  if(s->c[j]==0x0d||s->c[j]==0x0f||s->c[j]==0x0c)j++;
  else if(s->c[j]==0xf0){int k=operand_end(s,j+1,end);if(k==j+1)break;j=k;}
  else break;
 }
 return j;
}
static bool build(Mp *m,const Seq *s,int i,int end,int depth);
static bool strip_sub(Mp *m,const Seq *s,int a,int b,int depth){
 /* strip a single enclosing paren group */
 if(b-a>=2&&s->c[a]==0x10&&group_end(s,a,b)==b&&s->c[b-1]==0x11){a++;b--;}
 else if(b-a>=1&&s->c[a]==0x10&&group_end(s,a,b)==b){a++;} /* unclosed */
 if(a>=b)return false;
 return build(m,s,a,b,depth);
}
static bool build(Mp *m,const Seq *s,int i,int end,int depth){
 if(depth>MP_DEPTH)return false;
 while(i<end){
  uint16_t c=s->c[i];
  if(c==0x83||c==0xef2e){
   int e=operand_end(s,i+1,end);uint8_t start=operand_start(m,m->cur_after);
   if(start&&e>i+1){
    uint8_t o=m->cur_owner,sl=m->cur_slot;
    /* reuse div insertion, then fill denominator */
    if(!mp_insert_div(m))return false;
    if(!strip_sub(m,s,i+1,e,depth+1))return false;
    {uint8_t f=m->cur_owner;m->cur_owner=o;m->cur_slot=sl;m->cur_after=f;}
    i=e;continue;
   }
   if(!mp_insert_token(m,c))return false;i++;continue;
  }
  if(c==0xf0||c==0x0d||c==0x0f||c==0x0c){
   int e=c==0xf0?operand_end(s,i+1,end):i+1;
   uint8_t x,o=m->cur_owner,sl=m->cur_slot;
   if(c==0xf0&&e==i+1){if(!mp_insert_token(m,c))return false;i++;continue;}
   if(!mp_insert_pow(m))return false;x=m->cur_owner;
   if(c==0xf0){if(!strip_sub(m,s,i+1,e,depth+1))return false;}
   else{ if(c==0x0c){if(!mp_insert_token(m,0xb0)||!mp_insert_token(m,0x31))return false;}
         else if(!mp_insert_token(m,c==0x0d?0x32:0x33))return false;}
   m->cur_owner=o;m->cur_slot=sl;m->cur_after=x;i=e;continue;
  }
  if(c==0xbc&&i+1<end&&s->c[i+1]==0x10){ /* never produced: "sqrt(" is one token */ }
  if(c==0xbc){
   int e=group_end(s,i,end);uint8_t x,o=m->cur_owner,sl=m->cur_slot;
   if(!mp_insert_sqrt(m))return false;x=m->cur_owner;
   {int a=i+1,b=(e>i&&s->c[e-1]==0x11&&e<=end)?e-1:e;if(a<b&&!build(m,s,a,b,depth+1))return false;}
   m->cur_owner=o;m->cur_slot=sl;m->cur_after=x;
   if(!*headp(m,x,0))return false; i=e;continue;
  }
  if(!mp_insert_token(m,c))return false;i++;
 }
 return true;
}
bool mp_load(Mp *m,const uint8_t *tok,size_t n){
 static Seq s;
 mp_init(m);
 if(!seq_from(tok,n,&s)||!build(m,&s,0,s.n,0)||mp_has_holes(m)){mp_init(m);return false;}
 m->cur_owner=0;m->cur_slot=0;m->cur_after=last_of(m,0,0);return true;
}

int mp_leaf_open_depth(const Mp *m){
 int d=0;uint8_t x=mp_head(m,m->cur_owner,m->cur_slot);
 if(!m->cur_after)return 0;
 for(;x;x=m->n[x].next){
  if(m->n[x].type==MP_CHAR){uint16_t c=m->n[x].code;if(is_open_func(c))d++;else if(c==0x11&&d>0)d--;}
  if(x==m->cur_after)break;
 }
 return d;
}
