#include "../src/mp.h"
#include "../src/tokens.h"
#include "../src/expr.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static unsigned checks,valid;
#define CHECK(x) do{checks++;assert(x);}while(0)
static Mp m;
static void rt(const char *in,const char *want){
 uint8_t b[TOKEN_CAP],o[TOKEN_CAP*2];size_t n,k;char t[EXPR_TEXT+1];Expr e;
 CHECK(tokens_encode(in,b,&n,sizeof b));CHECK(mp_load(&m,b,n));
 CHECK(mp_tokens(&m,o,&k,sizeof o));CHECK(tokens_decode(o,k,t,sizeof t));
 if(want&&strcmp(t,want)){fprintf(stderr,"%s -> %s want %s\n",in,t,want);CHECK(0);}
 CHECK(expr_compile(&e,t));
}

/* template '/' operand capture, compared to measured native behaviour */
static void cap(const char *in,const char *want){
 uint8_t b[TOKEN_CAP],o[TOKEN_CAP*2];size_t n,k;char t[EXPR_TEXT+1];
 CHECK(tokens_encode(in,b,&n,sizeof b));CHECK(mp_load(&m,b,n));
 CHECK(mp_insert_div(&m));mp_insert_token(&m,'7');mp_right(&m);
 CHECK(mp_tokens(&m,o,&k,sizeof o));CHECK(tokens_decode(o,k,t,sizeof t));
 if(strcmp(t,want)){fprintf(stderr,"cap %s -> %s want %s\n",in,t,want);CHECK(0);}
}

static uint32_t grng=12345;
static unsigned rnd(unsigned n){grng=grng*1664525u+1013904223u;return (grng>>16)%n;}
static void gen(char *s,int depth){
 static const char *fn[]={"sin(","cos(","abs(","sqrt("};
 char a[160],b[160];
 switch(depth<=0?rnd(3):rnd(11)){
  case 0:sprintf(s,"%u",1+rnd(9));break;case 1:strcpy(s,"x");break;case 2:sprintf(s,"%u.5",rnd(9));break;
  case 3:gen(a,depth-1);gen(b,depth-1);sprintf(s,"(%s)/(%s)",a,b);break;
  case 4:gen(a,depth-1);gen(b,depth-1);sprintf(s,"(%s)^(%s)",a,b);break;
  case 5:gen(a,depth-1);sprintf(s,"%s%s)",fn[rnd(4)],a);break;
  case 6:gen(a,depth-1);gen(b,depth-1);sprintf(s,"%s+%s",a,b);break;
  case 7:gen(a,depth-1);gen(b,depth-1);sprintf(s,"(%s)*(%s)",a,b);break;
  case 8:gen(a,depth-1);sprintf(s,"(%s)^2",a);break;
  case 9:gen(a,depth-1);gen(b,depth-1);sprintf(s,"%s-(%s)",a,b);break;
  default:gen(a,depth-1);sprintf(s,"-(%s)",a);
 }
}
int main(void){
 uint32_t rng=99;int i,j;uint8_t o[256];size_t k;
 {static const struct{int dir;const char*want;}c[2]={{0,"((19)/(2))"},{1,"((1)/(29))"}};int q;
  for(q=0;q<2;q++){uint8_t o[TOKEN_CAP*2];size_t k;char t[EXPR_TEXT+1];
   mp_init(&m);mp_insert_token(&m,'1');CHECK(mp_insert_div(&m));mp_insert_token(&m,'2');
   mp_delete(&m);if(c[q].dir)mp_right(&m);else mp_left(&m);mp_insert_token(&m,'9');
   CHECK(mp_tokens(&m,o,&k,sizeof o));CHECK(tokens_decode(o,k,t,sizeof t));
   if(strcmp(t,c[q].want)){fprintf(stderr,"DEL seq %d -> %s\n",q,t);CHECK(0);}}}
 {uint8_t b[TOKEN_CAP];size_t n;CHECK(!tokens_encode("foo(1)@",b,&n,sizeof b));CHECK(tokens_encode("",b,&n,sizeof b)&&n==0);}
 rt("1/2","((1)/(2))");rt("sin(x)^2","sin(X)^(2)");rt("(x+1)/(x-1)","((X+1)/(X-1))");
 rt("1/2/3","((((1)/(2)))/(3))");rt("2^x^2","2^(X^(2))");rt("sqrt(x+1)/3","((sqrt(X+1))/(3))");
 rt("3/sin(x)^2","((3)/(sin(X)^(2)))");rt("x^(-1)","X^(-1)");
 cap("2+3","2+((3)/(7))");cap("sin(x)","((sin(X))/(7))");cap("sqrt(x)","((sqrt(X))/(7))");
 cap("(x+1)","((X+1)/(7))");cap("2x","((2X)/(7))");cap("x*y","X*((Y)/(7))");cap("-x","-((X)/(7))");cap("(x^2)^3","(((X^(2))^(3))/(7))");
 cap("x^2^3","((X^(2)^(3))/(7))");cap("12.5","((12.5)/(7))");cap("2+sin(3x)^2","2+((sin(3X)^(2))/(7))");
 { /* depth atomicity: refuse without mutation */
  Mp a;uint8_t b[64];size_t n2;int i2;
  mp_init(&m);for(i2=0;i2<MP_DEPTH;i2++)CHECK(mp_insert_pow(&m));
  mp_clear(&m);for(i2=0;i2<MP_DEPTH;i2++)CHECK(mp_insert_pow(&m));
  a=m;CHECK(!mp_insert_frac(&m));CHECK(!memcmp(&a,&m,sizeof a));(void)b;(void)n2;
  mp_init(&m);for(i2=0;i2<MP_DEPTH;i2++){CHECK(mp_insert_sqrt(&m));mp_insert_token(&m,'1');}
 }

 {int q2,w;for(q2=0;q2<3000;q2++){char src[400],text2[200];uint8_t b3[TOKEN_CAP],o3[256];size_t n4,k4;Expr e1,e2;Mp mm;float v[26]={0};
  gen(src,4);
  if(strlen(src)>110||!tokens_encode(src,b3,&n4,sizeof b3)||!tokens_decode(b3,n4,text2,200)||!expr_compile(&e1,text2))continue;
  if(!mp_load(&mm,b3,n4))continue; /* capacity refusal is allowed */
  CHECK(mp_tokens(&mm,o3,&k4,sizeof o3));CHECK(tokens_decode(o3,k4,text2,200));CHECK(expr_compile(&e2,text2));valid++;
  for(w=0;w<5;w++){static const float xs[]={-2.1f,0,0.7f,1.3f,3};float x,y;v[23]=xs[w];x=expr_eval(&e1,v);y=expr_eval(&e2,v);
   CHECK((x!=x)==(y!=y));if(x==x&&x-x==0){float d=x>y?x-y:y-x,ax=x<0?-x:x;if(!(d<=1e-3f+1e-3f*ax)){fprintf(stderr,"SEM %s -> %s (%f %f)\n",src,text2,x,y);CHECK(0);}}}
 }}
 /* native-measured navigation and editing */
 {uint8_t b[16],o2[64];size_t n3,k3;char tx[80];
  mp_init(&m);mp_insert_token(&m,'1');mp_insert_token(&m,'2');mp_insert_div(&m);mp_insert_token(&m,'3');mp_insert_token(&m,'4');
  mp_up(&m);mp_insert_token(&m,'9'); /* UP lands after 12 */
  CHECK(mp_tokens(&m,o2,&k3,sizeof o2)&&tokens_decode(o2,k3,tx,80)&&!strcmp(tx,"((129)/(34))"));
  mp_down(&m);mp_overwrite_token(&m,'8'); /* DOWN lands at denominator start, overwrite */
  CHECK(mp_tokens(&m,o2,&k3,sizeof o2)&&tokens_decode(o2,k3,tx,80)&&!strcmp(tx,"((129)/(84))"));
  mp_clear_key(&m);CHECK(!mp_empty(&m));CHECK(mp_has_holes(&m)); /* first CLEAR empties leaf */
  mp_clear_key(&m);CHECK(mp_empty(&m));            /* second clears all */
  (void)b;(void)n3;
  /* empty numerator DEL removes the whole fraction even with denominator */
  {uint8_t t[64];size_t n;
   mp_init(&m);mp_insert_sqrt(&m);mp_insert_token(&m,'1');mp_insert_token(&m,'2');mp_left(&m);mp_left(&m);mp_left(&m);
   mp_delete(&m);CHECK(mp_tokens(&m,t,&n,64)&&n==2&&t[0]=='1'&&t[1]=='2'&&mp_nodes_used(&m)==2);
   mp_init(&m);mp_insert_sqrt(&m);mp_insert_token(&m,'1');mp_insert_token(&m,'2');mp_left(&m);mp_left(&m);mp_left(&m);
   CHECK(mp_overwrite_token(&m,'9')&&mp_tokens(&m,t,&n,64)&&n==3&&t[0]=='9'&&t[1]=='1'&&t[2]=='2');}
  {uint8_t t[64];size_t n;char o[64];
   mp_init(&m);mp_insert_token(&m,'1');mp_insert_div(&m);mp_insert_token(&m,'2');
   mp_delete(&m);mp_left(&m);mp_insert_token(&m,'9');CHECK(mp_tokens(&m,t,&n,64)&&n>0);
   mp_init(&m);mp_insert_frac(&m);mp_insert_token(&m,'1');mp_down(&m);mp_insert_token(&m,'2');
   mp_delete(&m);CHECK(mp_nodes_used(&m)==3);mp_delete(&m);CHECK(mp_nodes_used(&m)==2);mp_delete(&m);CHECK(mp_empty(&m));(void)o;}
  mp_init(&m);mp_insert_frac(&m);mp_down(&m);mp_insert_token(&m,'5');mp_up(&m);mp_delete(&m);CHECK(mp_empty(&m)&&mp_nodes_used(&m)==0);
  /* empty exponent DEL leaves base */
  mp_init(&m);mp_insert_token(&m,'X');mp_insert_pow(&m);mp_delete(&m);
  CHECK(mp_tokens(&m,o2,&k3,sizeof o2)&&k3==1&&o2[0]=='X');
  /* nested 1/(2/3): UP bubbles */
  mp_init(&m);mp_insert_token(&m,'1');mp_insert_div(&m);mp_insert_frac(&m);mp_insert_token(&m,'2');mp_down(&m);mp_insert_token(&m,'3');
  mp_up(&m);mp_insert_token(&m,'7');mp_up(&m);mp_insert_token(&m,'8');
  CHECK(mp_tokens(&m,o2,&k3,sizeof o2)&&tokens_decode(o2,k3,tx,80)&&!strcmp(tx,"((18)/(((27)/(3))))"));
 }
 { int i3;mp_init(&m);for(i3=0;i3<MP_FRAC_NEST;i3++){CHECK(mp_insert_frac(&m));mp_down(&m);} /* 4 stacked bars ok */
  {Mp a=m;CHECK(!mp_insert_frac(&m));CHECK(!memcmp(&a,&m,sizeof a));} }
 /* editing */
 mp_init(&m);CHECK(mp_insert_frac(&m));CHECK(mp_has_holes(&m));
 CHECK(!mp_tokens(&m,o,&k,sizeof o));
 mp_insert_token(&m,'1');mp_down(&m);mp_insert_token(&m,'2');mp_right(&m);mp_insert_token(&m,'X');
 CHECK(mp_tokens(&m,o,&k,sizeof o)&&!mp_has_holes(&m));
 mp_left(&m);mp_left(&m);mp_left(&m);mp_delete(&m);
 /* template then cancel/clear */
 mp_clear(&m);CHECK(mp_empty(&m)&&mp_nodes_used(&m)==0);
 /* capacity */
 mp_init(&m);for(i=0;i<MP_NODES;i++)CHECK(mp_insert_token(&m,'1'));CHECK(!mp_insert_token(&m,'1'));CHECK(!mp_insert_frac(&m));
 /* depth */
 mp_init(&m);for(i=0;i<20;i++)if(!mp_insert_pow(&m))break;CHECK(i<=MP_DEPTH+1);
 /* fuzz: random ops never crash, node accounting stays consistent */
 for(j=0;j<3000;j++){
  mp_init(&m);
  for(i=0;i<300;i++){rng=rng*1664525u+1013904223u;switch((rng>>24)%12){
   case 0:mp_insert_token(&m,'0'+((rng>>8)%10));break;case 1:mp_insert_frac(&m);break;
   case 2:mp_insert_pow(&m);break;case 3:mp_insert_sqrt(&m);break;case 4:mp_insert_div(&m);break;
   case 5:mp_left(&m);break;case 6:mp_right(&m);break;case 7:mp_up(&m);break;case 8:mp_down(&m);break;
   case 9:case 10:mp_delete(&m);break;default:mp_insert_token(&m,0x70);}
   CHECK(mp_nodes_used(&m)<=MP_NODES);
  }
  if(mp_tokens(&m,o,&k,sizeof o)){
   uint8_t t2[256];size_t k2;Mp m2;char ta[300],tb[300];Expr ea,eb;float v[26]={0};
   if(tokens_decode(o,k,ta,300)&&expr_compile(&ea,ta)&&mp_load(&m2,o,k)){
    CHECK(mp_tokens(&m2,t2,&k2,sizeof t2));CHECK(tokens_decode(t2,k2,tb,300));
    CHECK(expr_compile(&eb,tb));v[23]=1.3f;
    {static const float xs[]={-2.1f,0,0.7f,1.3f,3};int q;valid++;
     for(q=0;q<5;q++){float x,y;v[23]=xs[q];x=expr_eval(&ea,v);y=expr_eval(&eb,v);
      CHECK((x!=x)==(y!=y));CHECK((x-x==0)==(y-y==0));
      if(x==x&&x-x==0){float d=x>y?x-y:y-x,ax=x<0?-x:x;CHECK(d<=1e-3f+1e-4f*ax);}}}
   }
  }
 }
 CHECK(valid>50);printf("%u mp checks passed, %u fuzz cases compiled and semantically round-tripped\n",checks,valid);return 0;
}
