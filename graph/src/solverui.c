#include "native.h"
#ifdef BUILD_SOLVE
#include "ui.h"
#include "expr.h"
#include "solve.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static char equation[EXPR_TEXT+1]="x^2+3x=7";
static Expr expression;
static float vars[26],lower=-10,upper=10;
static int variable=23;
static bool used[26];
static void find_variables(void){
    int i;memset(used,0,sizeof(used));
    if(!expr_compile(&expression,equation))return;
    for(i=0;i<expression.count;i++)if(expression.code[i].op==E_VAR)used[expression.code[i].arg]=true;
    if(!used[variable])for(i=0;i<26;i++)if(used[i]){variable=i;break;}
}
static void parameters(bool select_variable){
    char labels[26][45];const char *items[26];int indexes[26],n,i,choice=0;
    for(;;){
        n=0;
        for(i=0;i<26;i++)if(used[i]){
            char a[20];format(a,vars[i]);indexes[n]=i;
            if(select_variable)sprintf(labels[n],"%c %s",'a'+i,i==variable?"(solve for this)":"");
            else if(i==variable)sprintf(labels[n],"%c   unknown (solve for this)",'a'+i);
            else sprintf(labels[n],"%c = %s",'a'+i,a);
            items[n]=labels[n];n++;
        }
        if(!n){note("VARIABLES","No variables. Enter an equation first.");return;}
        choice=menu(select_variable?"SOLVE FOR":"GIVEN VALUES",items,n,choice,NULL);
        if(choice<0)return;
        i=indexes[choice];
        if(select_variable){variable=i;return;}
        if(i==variable){note("UNKNOWN","Choose the unknown with Solve for.");continue;}
        char title[30];sprintf(title,"GIVEN VALUE OF %c",'a'+i);number(title,&vars[i]);
    }
}
static bool progress(int done,int total){
    if(done%32==0){
        char s[50];chrome("SOLVING",NULL,"CLEAR cancel");
        sprintf(s,"Searching for %c in range",'a'+variable);text(12,70,s,INK);
        rect(12,105,296,5,LINE);rect(12,105,296*done/total,5,INK);
        text(12,133,"Brackets + bisection + Newton",MID);present();
    }
    kb_Scan();return !(kb_Data[6]&kb_Clear);
}
static void closed_form(const Roots *r){
    char s[100],a[24],b[24],c[24],d[24];float *p=(float*)r->coef;int k;
    chrome("POLYNOMIAL FORM",NULL,"ENTER / CLEAR  back");
    sprintf(s,"Solve for %c. Coefficients include givens.",'a'+variable);text(10,36,s,MID);
    if(r->degree==1){
        format(a,-p[0]);format(b,p[1]);sprintf(s,"%c = (%s) / (%s)",'a'+variable,a,b);text(10,71,s,INK);
        text(10,103,"Linear, exact coefficient form",MID);
    }else if(r->degree==2){
        float disc=p[1]*p[1]-4*p[2]*p[0];
        format(a,-p[1]);format(b,disc);format(c,2*p[2]);
        sprintf(s,"%c = (%s +/- sqrt(%s))",'a'+variable,a,b);text(10,68,s,INK);
        sprintf(s,"    / (%s)",c);text(10,86,s,INK);
        format(a,p[2]);format(b,p[1]);format(c,p[0]);sprintf(s,"a %s   b %s   c %s",a,b,c);text(10,122,s,DARK);
        text(10,153,"Quadratic formula, real roots if D >= 0",MID);
    }else if(r->degree==3){
        float aa=p[2]/p[3],bb=p[1]/p[3],cc=p[0]/p[3];
        float pp=bb-aa*aa/3,qq=2*aa*aa*aa/27-aa*bb/3+cc,dd=qq*qq/4+pp*pp*pp/27;
        text(10,62,"t^3 + p*t + q = 0",INK);
        format(a,pp);format(b,qq);format(c,dd);format(d,-aa/3);
        sprintf(s,"p %s    q %s",a,b);text(10,85,s,DARK);
        sprintf(s,"D %s    %c = t + (%s)",c,'a'+variable,d);text(10,103,s,DARK);
        if(dd>=0){
            text(10,135,"t = cbrt(-q/2 + sqrt(D))",INK);
            text(10,153,"  + cbrt(-q/2 - sqrt(D))",INK);
        }else{
            text(10,135,"t = 2*sqrt(-p/3)*cos(theta-2k*pi/3)",INK);
            text(10,153,"theta=acos(3q/(p*2sqrt(-p/3)))/3",DARK);
            text(10,171,"k = 0, 1, 2 gives all three real roots",MID);
        }
    }
    text(10,197,"Numeric display uses 6 significant digits.",MID);present();release_keys();
    for(;;){k=key();if(k==kb_KeyEnter||k==kb_KeyClear||k==kb_KeyMode)break;}release_keys();
}
static void results(const Roots *r){
    int top=0;bool dirty=true;release_keys();
    for(;;){
        if(dirty){
            char s[100],a[25];int i;
            chrome("ROOTS",r->degree>=0?"POLYNOMIAL":"NUMERICAL",r->degree>=1?"UP/DOWN scroll   MATH form   CLEAR back":"UP/DOWN scroll   CLEAR back");
            if(r->identity)text(10,37,"Every value in the range is a solution.",INK);
            else {sprintf(s,"%d real root%s in range%s",r->count,r->count==1?"":"s",r->truncated?" (limit 24)":"");text(10,37,s,INK);}
            if(r->count>6){int last=top+6;if(last>r->count)last=r->count;sprintf(s,"%d-%d/%d",top+1,last,r->count);text(310-6*strlen(s),37,s,MID);}
            if(!r->count&&!r->identity)text(10,82,r->cancelled?"Search cancelled.":"No roots found in this range.",DARK);
            for(i=top;i<r->count&&i<top+6;i++){
                char b[25];float old=vars[variable],residual;
                vars[variable]=r->x[i];residual=expr_eval(&expression,vars);vars[variable]=old;
                format(a,r->x[i]);format(b,residual);
                sprintf(s,"%02d   %c = %s",i+1,'a'+variable,a);
                if((i-top)%2==0)rect(6,62+(i-top)*22,308,22,WASH);
                text(12,66+(i-top)*22,s,INK);
            }
            if(r->degree<0)text(10,200,"Scan can miss close roots; narrow the range.",MID);
            else if(r->degree>=1)text(10,200,"MATH  exact coefficient / closed form",MID);
            if(r->cancelled)text(230,37,"cancelled",MID);
            present();dirty=false;
        }
        int k=key();if(k==kb_KeyClear||k==kb_KeyMode||k==kb_KeyEnter)break;
        if(k==kb_KeyDown&&top+6<r->count){top++;dirty=true;}
        if(k==kb_KeyUp&&top>0){top--;dirty=true;}
        if(k==kb_KeyMath&&r->degree>=1){closed_form(r);dirty=true;}
    }release_keys();
}
static void solve_equation(void){
    Roots r;
    if(!expr_compile(&expression,equation)){note("SYNTAX","Edit the equation before solving.");return;}
    solve_roots(&expression,vars,variable,lower,upper,&r,progress);
    results(&r);
}
static void linear_system(int n){
    static float two[3][4]={{1,1,3,0},{1,-1,1,0},{0}};
    static float three[3][4]={{1,1,1,6},{1,-1,1,2},{1,1,-1,0}};
    float (*m)[4]=n==2?two:three;int row=0,col=0;bool dirty=true;release_keys();
    for(;;){
        if(dirty){
            char s[60],a[25];int i,j;
            chrome(n==2?"2 x 2 LINEAR SYSTEM":"3 x 3 LINEAR SYSTEM","A x = b","ARROWS cell   ENTER edit   TRACE solve");
            text(12,37,"Coefficients",MID);text(244,37,"Right side",MID);
            for(j=0;j<=n;j++){
                sprintf(s,j<n?"%c":"=",'x'+j);text(20+j*76,62,s,INK);
            }
            for(i=0;i<n;i++)for(j=0;j<=n;j++){
                int x=10+j*76,y=87+i*34;
                rect(x,y,72,28,i==row&&j==col?INK:WASH);
                format(a,m[i][j]);a[11]=0;text(x+4,y+8,a,i==row&&j==col?PAPER:INK);
            }
            text(12,197,"CLEAR back. Rows represent equations.",MID);present();dirty=false;
        }
        int k=key();
        if(k==kb_KeyClear||k==kb_KeyMode)break;
        if(k==kb_KeyLeft){col=(col+n)%(n+1);dirty=true;}
        if(k==kb_KeyRight){col=(col+1)%(n+1);dirty=true;}
        if(k==kb_KeyUp){row=(row+n-1)%n;dirty=true;}
        if(k==kb_KeyDown){row=(row+1)%n;dirty=true;}
        if(k==kb_KeyEnter){
            char title[50];sprintf(title,"ROW %d, %s %d",row+1,col==n?"RIGHT SIDE":"COEFFICIENT",col+1);
            number(title,&m[row][col]);dirty=true;
        }
        if(k==kb_KeyTrace){
            float out[3];int status=solve_linear((const float (*)[4])m,n,out),i;char s[70],a[25];
            chrome("SYSTEM SOLUTION",NULL,"ENTER / CLEAR  back");
            if(status==0)text(12,70,"Infinitely many solutions (dependent).",INK);
            else if(status<0)text(12,70,"No solution (inconsistent equations).",INK);
            else {
                text(12,39,"Unique solution",MID);
                for(i=0;i<n;i++){format(a,out[i]);sprintf(s,"%c = %s",'x'+i,a);text(16,75+i*34,s,INK);}
            }
            text(12,195,"Scaled partial-pivot elimination",MID);present();release_keys();
            for(;;){k=key();if(k==kb_KeyEnter||k==kb_KeyClear||k==kb_KeyMode)break;}
            release_keys();dirty=true;
        }
    }release_keys();
}
static void range(void){
    float a=lower,b=upper;
    if(!number("SEARCH LOWER BOUND",&a)||!number("SEARCH UPPER BOUND",&b))return;
    if(a>=b||b-a<1e-6f||b-a>1e8f){note("RANGE","Use increasing bounds, width 1e-6 to 1e8.");return;}
    lower=a;upper=b;
}
int main(void){
    native_prepare();
    int selection=0;bool dirty=true,running=true;find_variables();ui_begin();
    while(running){
        if(dirty){
            char a[25],b[25],s[100];int i;
            const char*labels[]={"Find roots","Edit equation","Solve for / given values","Search range","2 x 2 linear system","3 x 3 linear system"};
            chrome("SOLVE","RAD","Y= equation   ENTER select   CLEAR exit");
            text(12,34,"EQUATION",MID);rect(8,52,304,37,WASH);
            snprintf(s,sizeof(s),"%.48s",equation);text(12,64,s,INK);
            format(a,lower);format(b,upper);sprintf(s,"%c unknown   [%s, %s]",'a'+variable,a,b);text(12,94,s,MID);
            for(i=0;i<6;i++){
                int y=116+i*16;if(i==selection){rect(8,y-1,304,16,INK);text(14,y,labels[i],PAPER);}else text(14,y,labels[i],DARK);
            }
            present();dirty=false;
        }
        int k=key();
        if(k==kb_KeyClear||k==kb_KeyMode)running=false;
        else if(k==kb_KeyUp){selection=(selection+5)%6;dirty=true;}
        else if(k==kb_KeyDown){selection=(selection+1)%6;dirty=true;}
        else if(k==kb_KeyYequ){edit("EQUATION",equation,EXPR_TEXT);find_variables();dirty=true;}
        else if(k==kb_KeyEnter){
            if(selection==0)solve_equation();
            if(selection==1){edit("EQUATION",equation,EXPR_TEXT);find_variables();}
            if(selection==2){
                static const char*const opts[]={"Choose unknown variable","Set given values"};
                int choice=menu("VARIABLES",opts,2,0,NULL);if(choice>=0)parameters(choice==0);
            }
            if(selection==3)range();if(selection==4)linear_system(2);if(selection==5)linear_system(3);
            dirty=true;
        }
    }
    release_keys();ui_end();return 0;
}
#endif
