#include "expr.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
typedef struct { Expr *e; const char *start,*p; int nesting,stack; } Parser;
static void space(Parser *p){while(isspace((unsigned char)*p->p))p->p++;}
static bool fail(Parser *p){if(!p->e->error)p->e->error=(unsigned int)(p->p-p->start)+1;return false;}
static bool emit(Parser *p,int op,float val,int arg){
    Expr *e=p->e;
    if(e->count>=EXPR_MAX)return fail(p);
    if(op==E_NUM||op==E_VAR)p->stack++;
    else if(op>=E_ADD&&op<=E_POW)p->stack--;
    if(p->stack<1||p->stack>EXPR_STACK)return fail(p);
    if(p->stack>e->depth)e->depth=p->stack;
    e->code[e->count++]=(Instr){op,arg,val};return true;
}
static bool expression(Parser*,int);
static bool number_token(Parser *p){
    char token[EXPR_TEXT+1],*end;const char *start=p->p,*q=p->p,*exponent;float value;int n;
    while(isdigit((unsigned char)*q))q++;
    if(*q=='.'){q++;while(isdigit((unsigned char)*q))q++;}
    if(q==start||(q==start+1&&*start=='.'))return fail(p);
    if(*q=='e'||*q=='E'){
        exponent=q+1;if(*exponent=='+'||*exponent=='-')exponent++;
        if(isdigit((unsigned char)*exponent)){q=exponent;while(isdigit((unsigned char)*q))q++;}
    }
    n=q-start;memcpy(token,start,n);token[n]=0;value=strtof(token,&end);
    if(end!=token+n||!isfinite(value))return fail(p);
    p->p=q;return emit(p,E_NUM,value,0);
}
static bool atom(Parser *p){
    char name[12];int n=0,op=-1;
    space(p);
    if(++p->nesting>24)return fail(p);
    if(*p->p=='+'||*p->p=='-'){
        bool neg=*p->p++=='-';
        if(!expression(p,25))return false;
        p->nesting--;return !neg||emit(p,E_NEG,0,0);
    }
    if(*p->p=='('){
        p->p++;if(!expression(p,0))return false;space(p);
        if(*p->p!=')')return fail(p);p->p++;p->nesting--;return true;
    }
    if(isdigit((unsigned char)*p->p)||*p->p=='.'){
        p->nesting--;return number_token(p);
    }
    if(*p->p>='A'&&*p->p<='Z'){int v=*p->p++-'A';p->nesting--;return emit(p,E_VAR,0,v);}
    if(isalpha((unsigned char)*p->p)){
        while(isalpha((unsigned char)*p->p)){
            if(n>=11)return fail(p);name[n++]=tolower((unsigned char)*p->p++);
        }name[n]=0;
        p->nesting--;
        if(n==1){if(name[0]=='e')return emit(p,E_NUM,2.71828182846f,0);return emit(p,E_VAR,0,name[0]-'a');}
        if(!strcmp(name,"pi"))return emit(p,E_NUM,3.14159265359f,0);
        if(!strcmp(name,"asin"))op=E_ASIN;
        if(!strcmp(name,"acos"))op=E_ACOS;
        if(!strcmp(name,"atan"))op=E_ATAN;
        if(!strcmp(name,"cbrt"))op=E_CBRT;
        if(!strcmp(name,"sin"))op=E_SIN;
        if(!strcmp(name,"cos"))op=E_COS;
        if(!strcmp(name,"tan"))op=E_TAN;
        if(!strcmp(name,"sqrt"))op=E_SQRT;
        if(!strcmp(name,"ln"))op=E_LN;
        if(!strcmp(name,"log"))op=E_LOG;
        if(!strcmp(name,"abs"))op=E_ABS;
        if(!strcmp(name,"exp"))op=E_EXP;
        if(op<0)return fail(p);space(p);
        if(*p->p!='(')return fail(p);
        /* atom handles balanced parentheses, bounded by the parser nesting cap. */
        p->nesting++;if(!atom(p))return false;p->nesting--;
        return emit(p,op,0,0);
    }
    return fail(p);
}
static bool expression(Parser *p,int min){
    if(!atom(p))return false;
    for(;;){
        int op,prec;bool implicit=false;space(p);
        switch(*p->p){
        case '+':op=E_ADD;prec=10;break;
        case '-':op=E_SUB;prec=10;break;
        case '*':op=E_MUL;prec=20;break;
        case '/':op=E_DIV;prec=20;break;
        case '^':op=E_POW;prec=30;break;
        default:
            if(*p->p=='('||isalpha((unsigned char)*p->p)){op=E_MUL;prec=20;implicit=true;}
            else return true;
        }
        if(prec<min)return true;
        if(!implicit)p->p++;
        if(++p->nesting>24)return fail(p);
        if(!expression(p,prec+(op==E_POW?0:1)))return false;
        p->nesting--;
        /* Specialize common powers without a floating-point pow call. */
        if(op==E_POW&&p->e->count&&p->e->code[p->e->count-1].op==E_NUM){
            float q=p->e->code[p->e->count-1].value;
            if(q==2||q==3){p->e->count--;p->stack--;op=q==2?E_SQUARE:E_CUBE;}
        }
        if(!emit(p,op,0,0))return false;
    }
}
bool expr_compile(Expr *e,const char *s){
    Parser p={e,s,s,0,0};memset(e,0,sizeof(*e));
    if(strlen(s)>EXPR_TEXT){e->error=EXPR_TEXT;return false;}
    if(!expression(&p,0))return false;space(&p);
    if(*p.p=='='){
        p.p++;if(!expression(&p,0)||!emit(&p,E_SUB,0,0))return false;space(&p);
    }
    if(*p.p||p.stack!=1)return fail(&p);
    return true;
}
float expr_eval(const Expr *e,const float vars[26]){
    float s[EXPR_STACK],a,b;int n=0,i;
    if(e->error||!e->count)return NAN;
    for(i=0;i<e->count;i++){
        Instr q=e->code[i];
        if(q.op==E_NUM){s[n++]=q.value;continue;}
        if(q.op==E_VAR){s[n++]=vars[q.arg];continue;}
        if(q.op>=E_ADD&&q.op<=E_POW){
            b=s[--n];a=s[n-1];
            switch(q.op){
            case E_ADD:a+=b;break;case E_SUB:a-=b;break;case E_MUL:a*=b;break;
            case E_DIV:a=b==0?NAN:a/b;break;default:a=(a<0&&b!=floorf(b))||(a==0&&b<0)?NAN:powf(a,b);break;
            }s[n-1]=a;continue;
        }
        a=s[n-1];
        if(!isfinite(a)){s[n-1]=NAN;continue;}
        switch(q.op){
        case E_NEG:a=-a;break;case E_SIN:a=sinf(a);break;case E_COS:a=cosf(a);break;
        case E_TAN:{float c=cosf(a);a=fabsf(c)<1e-6f?NAN:sinf(a)/c;break;}case E_SQRT:a=a<0?NAN:sqrtf(a);break;case E_LN:a=a<=0?NAN:logf(a);break;
        case E_LOG:a=a<=0?NAN:log10f(a);break;case E_ABS:a=fabsf(a);break;case E_EXP:a=expf(a);break;
        case E_ASIN:a=fabsf(a)>1?NAN:asinf(a);break;case E_ACOS:a=fabsf(a)>1?NAN:acosf(a);break;
        case E_ATAN:a=atanf(a);break;case E_CBRT:a=cbrtf(a);break;
        case E_SQUARE:a*=a;break;case E_CUBE:a=a*a*a;break;
        }s[n-1]=a;
    }return s[0];
}
static bool pmul(float a[4],const float b[4]){
    float c[7]={0};int i,j;
    for(i=0;i<4;i++)for(j=0;j<4;j++)c[i+j]+=a[i]*b[j];
    if(c[4]!=0||c[5]!=0||c[6]!=0)return false;
    memcpy(a,c,4*sizeof(float));return true;
}
int expr_polynomial(const Expr *e,const float vars[26],int variable,float out[4]){
    float s[EXPR_STACK][4]={{0}};int n=0,i,j,degree=0;
    if(e->error)return -1;
    for(i=0;i<e->count;i++){
        Instr q=e->code[i];float *a,*b;
        if(q.op==E_NUM||q.op==E_VAR){
            memset(s[n],0,sizeof(s[n]));
            if(q.op==E_VAR&&q.arg==variable)s[n][1]=1;
            else s[n][0]=q.op==E_NUM?q.value:vars[q.arg];n++;continue;
        }
        if(q.op>=E_ADD&&q.op<=E_POW){
            b=s[--n];a=s[n-1];
            if(q.op==E_ADD||q.op==E_SUB){for(j=0;j<4;j++)a[j]+=q.op==E_ADD?b[j]:-b[j];}
            else if(q.op==E_MUL){if(!pmul(a,b))return -1;}
            else if(q.op==E_DIV){if(b[1]||b[2]||b[3]||b[0]==0)return -1;for(j=0;j<4;j++)a[j]/=b[0];}
            else return -1;
            continue;
        }
        a=s[n-1];
        if(q.op==E_NEG){for(j=0;j<4;j++)a[j]=-a[j];}
        else if(q.op==E_SQUARE||q.op==E_CUBE){
            float bcopy[4];memcpy(bcopy,a,sizeof(bcopy));
            if(!pmul(a,bcopy))return -1;
            if(q.op==E_CUBE&&!pmul(a,bcopy))return -1;
        }else return -1;
    }
    for(j=0;j<4;j++){if(!isfinite(s[0][j]))return -1;out[j]=s[0][j];if(out[j]!=0)degree=j;}
    return degree;
}
