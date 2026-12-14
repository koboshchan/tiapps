#include "../src/tokens.h"
#include "../src/expr.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
static unsigned checks;
#define CHECK(x) do{checks++;assert(x);}while(0)
static void roundtrip(const char *s,float x,float want){
 uint8_t bytes[TOKEN_CAP];size_t n;char text[EXPR_TEXT+1];Expr e;float vars[26]={0};vars[23]=x;vars[0]=3;vars[4]=7;
 CHECK(tokens_encode(s,bytes,&n,sizeof(bytes)));CHECK(tokens_decode(bytes,n,text,sizeof(text)));
 CHECK(expr_compile(&e,text));CHECK(fabsf(expr_eval(&e,vars)-want)<0.0001f);
}
int main(void){
 uint8_t bytes[TOKEN_CAP];size_t n;char text[EXPR_TEXT+1];Expr e;uint32_t rng=847121;int i,j;
 roundtrip("sin(x)^2+cos(x)^2",0.4f,1);roundtrip("sqrt(4)+cbrt(-8)",0,0);
 roundtrip("asin(1)+acos(1)+atan(0)",0,1.5707963f);
 roundtrip("X^3-X=0",1,0);roundtrip("1e-3+2e+2",0,200.001f);
 roundtrip("exp(1)-e",0,0);roundtrip("log(100)+ln(e)",0,3);
 roundtrip("A(X+2)",2,12);roundtrip("E+e",0,9.7182818f);
 roundtrip("2E+3",0,17);roundtrip("X^(-1)",2,0.5f);
 {const uint8_t eq[]={0xc2,0x58,0x6a,0x30};CHECK(tokens_decode(eq,sizeof(eq),text,sizeof(text)));CHECK(!strcmp(text,"sin(X)=0"));CHECK(expr_compile(&e,text));}
 {const uint8_t eq[]={0xbc,0x34};CHECK(tokens_decode(eq,sizeof(eq),text,sizeof(text)));CHECK(!strcmp(text,"sqrt(4)"));}
 {const uint8_t fraction[]={0x31,0xef,0x2e,0x32};CHECK(tokens_decode(fraction,sizeof(fraction),text,sizeof(text)));CHECK(!strcmp(text,"1/2"));}
 CHECK(!tokens_decode((uint8_t[]){0xbb},1,text,sizeof(text)));
 CHECK(!tokens_decode((uint8_t[]){0x5e,0x10},2,text,sizeof(text)));
 CHECK(!tokens_decode((uint8_t[]){0x04},1,text,sizeof(text)));
 CHECK(!tokens_decode((uint8_t[]){0x11},1,text,sizeof(text)));
 CHECK(!tokens_decode((uint8_t[]){0xc2,0x58},2,text,4));
 CHECK(!tokens_encode("sin(x)",bytes,&n,2));
 CHECK(tokens_decode(NULL,0,text,sizeof(text))&&!text[0]);
 CHECK(!tokens_decode(NULL,0,text,0));
 for(i=0;i<100000;i++){
  size_t len=i%TOKEN_CAP;
  for(j=0;j<(int)len;j++){rng=rng*1664525u+1013904223u;bytes[j]=rng>>24;}
  if(tokens_decode(bytes,len,text,sizeof(text))){CHECK(strlen(text)<sizeof(text));expr_compile(&e,text);}
 }
 printf("%u token checks and 100000 malformed-token cases passed\n",checks);return 0;
}
