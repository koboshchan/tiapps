#include "../src/expr.h"
#include "../src/solve.h"
#include <stdio.h>
#include <math.h>
#include <assert.h>
#include <string.h>
static int checks;
#define CHECK(x) do { checks++; if(!(x)){fprintf(stderr,"FAIL line %d %s\n",__LINE__,#x);return 1;} } while(0)
static bool near(float a,float b){return fabsf(a-b)<0.0002f*(1+fabsf(b));}
int main(void){
    Expr e;float v[26]={0},out[3];Roots r;int i;
    struct {const char*s;float y;} cases[]={
        {"2+3*4",14},{"2^3^2",512},{"-2^2",-4},{"(-2)^2",4},{"2^-2",.25},
        {"3x+2",11},{"2(x+1)",8},{"(x+1)(x-1)",8},{"sin(pi/2)",1},{"cos(0)+tan(0)",1},
        {"sqrt(9)+ln(e)+log(100)",6},{"abs(-3)",3},{"exp(0)",1},{"x^2+3x=7",11},
        {"a*x+b",8},{"2e",5.43656366f},{"0.25+.5",.75},{"x^3",27}
    };
    v['x'-'a']=3;v[0]=2;v[1]=2;
    for(i=0;i<(int)(sizeof(cases)/sizeof(*cases));i++){CHECK(expr_compile(&e,cases[i].s));CHECK(near(expr_eval(&e,v),cases[i].y));}
    const char *bad[]={"","(","sin x","sin(","foo(x)","2+","x==2","x=2=3","2..3","sqrt()","1e999","@","2**3"};
    /* Adjacent numeric tokens must not be silently treated as multiplication. */
    for(i=0;i<(int)(sizeof(bad)/sizeof(*bad));i++)CHECK(!expr_compile(&e,bad[i]));
    CHECK(expr_compile(&e,"1/0"));CHECK(!isfinite(expr_eval(&e,v)));
    CHECK(expr_compile(&e,"sqrt(-1)"));CHECK(!isfinite(expr_eval(&e,v)));
    CHECK(expr_compile(&e,"x^2+3x=7"));solve_roots(&e,v,23,-10,10,&r,NULL);
    CHECK(r.count==2);CHECK(near(r.x[0],(-3-sqrtf(37))/2));CHECK(near(r.x[1],(-3+sqrtf(37))/2));
    CHECK(expr_compile(&e,"(x-1)^2"));solve_roots(&e,v,23,-10,10,&r,NULL);CHECK(r.count==1&&near(r.x[0],1));
    CHECK(expr_compile(&e,"(x-1)(x-2)(x-3)"));solve_roots(&e,v,23,-10,10,&r,NULL);CHECK(r.count==3);for(i=0;i<3;i++)CHECK(near(r.x[i],i+1));
    CHECK(expr_compile(&e,"x^3+x+1"));solve_roots(&e,v,23,-10,10,&r,NULL);CHECK(r.count==1&&near(r.x[0],-.6823278f));
    CHECK(expr_compile(&e,"sin(x)"));solve_roots(&e,v,23,-10,10,&r,NULL);CHECK(r.count==7);
    CHECK(expr_compile(&e,"1/x"));solve_roots(&e,v,23,-10,10,&r,NULL);CHECK(r.count==0);
    CHECK(expr_compile(&e,"tan(x)"));solve_roots(&e,v,23,-5,5,&r,NULL);CHECK(r.count==3);
    CHECK(expr_compile(&e,"(x-.1234)^4"));solve_roots(&e,v,23,-2,2,&r,NULL);CHECK(r.count==1&&near(r.x[0],.1234f));
    CHECK(expr_compile(&e,"x^2+1"));solve_roots(&e,v,23,-10,10,&r,NULL);CHECK(r.count==0);
    CHECK(expr_compile(&e,"a*x+b=8"));solve_roots(&e,v,0,-10,10,&r,NULL);CHECK(r.count==1&&near(r.x[0],2));
    CHECK(expr_compile(&e,"x=x"));solve_roots(&e,v,23,-10,10,&r,NULL);CHECK(r.identity);
    CHECK(v[23]==3);CHECK(v[0]==2);
    float m[3][4]={{1,1,3,0},{1,-1,1,0},{0}};
    CHECK(solve_linear(m,2,out)==1);CHECK(near(out[0],2)&&near(out[1],1));
    float m3[3][4]={{1,1,1,6},{1,-1,1,2},{1,1,-1,0}};
    CHECK(solve_linear(m3,3,out)==1);CHECK(near(out[0],1)&&near(out[1],2)&&near(out[2],3));
    float dependent[3][4]={{1,1,2,0},{2,2,4,0},{0}};
    CHECK(solve_linear(dependent,2,out)==0);
    dependent[1][2]=5;CHECK(solve_linear(dependent,2,out)==-1);
    CHECK(expr_compile(&e,"ln(0)"));CHECK(!isfinite(expr_eval(&e,v)));
    CHECK(expr_compile(&e,"log(-1)"));CHECK(!isfinite(expr_eval(&e,v)));
    CHECK(expr_compile(&e,"(-2)^.5"));CHECK(!isfinite(expr_eval(&e,v)));
    CHECK(expr_compile(&e,"0^-1"));CHECK(!isfinite(expr_eval(&e,v)));
    CHECK(expr_compile(&e,"2e-3+2e"));CHECK(near(expr_eval(&e,v),.002f+5.43656366f));
    CHECK(expr_compile(&e,"x^3-.00001"));solve_roots(&e,v,23,-1,1,&r,NULL);
    CHECK(r.count==1&&near(r.x[0],.02154435f));
    CHECK(expr_compile(&e,"x^3"));solve_roots(&e,v,23,-1,1,&r,NULL);CHECK(r.count==1&&near(r.x[0],0));
    float scaled[3][4]={{2,4,10,0},{3,-3,6,0},{0}};
    CHECK(solve_linear(scaled,2,out)==1);CHECK(near(out[0],3)&&near(out[1],1));
    char deep[121];memset(deep,'(',60);deep[60]='1';memset(deep+61,')',59);deep[120]=0;CHECK(!expr_compile(&e,deep));
    printf("%d checks passed\n",checks);return 0;
}
