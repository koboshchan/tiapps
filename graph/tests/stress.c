#include "../src/expr.h"
#include "../src/solve.h"
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
void format(char*,float);
static uint32_t rng=0x658021;
static uint32_t random_u32(void){rng=rng*1664525u+1013904223u;return rng;}
int main(void){
    Expr e;float vars[26]={0},out[3];char s[EXPR_TEXT+1],formatted[20];int n,i,j,k;
    const char chars[]="0123456789xabc()+-*/^.= sincotaqlregbp";
    for(n=0;n<100000;n++){
        int len=random_u32()%(EXPR_TEXT+1);
        for(i=0;i<len;i++)s[i]=chars[random_u32()%(sizeof(chars)-1)];s[len]=0;
        if(expr_compile(&e,s)){float co[4];expr_eval(&e,vars);expr_polynomial(&e,vars,23,co);}
    }
    for(n=0;n<2000;n++){
        float m[3][4],answer[3]={2,-3,4};
        for(i=0;i<3;i++){
            m[i][3]=0;
            for(j=0;j<3;j++){m[i][j]=(int)(random_u32()%7)-3;if(i==j)m[i][j]+=12;m[i][3]+=m[i][j]*answer[j];}
        }
        assert(solve_linear(m,3,out)==1);
        for(j=0;j<3;j++)assert(fabsf(out[j]-answer[j])<1e-4f);
    }
    for(k=-6;k<7;k++){
        Roots r;sprintf(s,"(x-(%d))*(x-(%d))*(x-(%d))",k,k+1,k+3);
        assert(expr_compile(&e,s));solve_roots(&e,vars,23,-20,20,&r,0);assert(r.count==3);
        assert(fabsf(r.x[0]-k)<.002f&&fabsf(r.x[1]-(k+1))<.002f&&fabsf(r.x[2]-(k+3))<.002f);
    }
    for(n=0;n<5000;n++){
        union{float f;uint32_t u;}v;v.u=random_u32();memset(formatted,0,sizeof(formatted));
        format(formatted,v.f);assert(memchr(formatted,0,sizeof(formatted)));
    }
    puts("100000 malformed inputs, 2000 systems, 13 cubic fixtures, 5000 float formats passed");return 0;
}
