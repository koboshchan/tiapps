#include "solve.h"
#include <math.h>
#include <string.h>
static void add(Roots *r,float x,float lo,float hi){
    int i,j;
    if(!isfinite(x)||x<lo-1e-5f||x>hi+1e-5f)return;
    for(i=0;i<r->count;i++)if(fabsf(r->x[i]-x)<2e-5f*(1+fabsf(x)))return;
    if(r->count==MAX_ROOTS){r->truncated=true;return;}
    for(i=0;i<r->count&&r->x[i]<x;i++);
    for(j=r->count;j>i;j--)r->x[j]=r->x[j-1];
    r->x[i]=x;r->count++;
}
static float value(const Expr *e,float *v,int var,float x){v[var]=x;return expr_eval(e,v);}
static float cubert(float x){return x<0?-powf(-x,1.0f/3):powf(x,1.0f/3);}
static void polynomial(Roots *r,float lo,float hi){
    float *c=r->coef,a,b,d,q,z,disc,p;
    if(r->degree==0){r->identity=c[0]==0;return;}
    if(r->degree==1){add(r,-c[0]/c[1],lo,hi);return;}
    if(r->degree==2){
        disc=c[1]*c[1]-4*c[2]*c[0];
        if(disc<0)return;
        q=-0.5f*(c[1]+copysignf(sqrtf(disc),c[1]));
        if(q==0)add(r,0,lo,hi);else {add(r,q/c[2],lo,hi);add(r,c[0]/q,lo,hi);}return;
    }
    if(c[0]==0){
        Roots rest;int i;memset(&rest,0,sizeof(rest));
        rest.degree=2;rest.coef[0]=c[1];rest.coef[1]=c[2];rest.coef[2]=c[3];
        polynomial(&rest,lo,hi);add(r,0,lo,hi);
        for(i=0;i<rest.count;i++)add(r,rest.x[i],lo,hi);return;
    }
    a=c[2]/c[3];b=c[1]/c[3];d=c[0]/c[3];
    p=b-a*a/3;q=2*a*a*a/27-a*b/3+d;
    disc=q*q/4+p*p*p/27;
    if(disc>1e-7f*(fabsf(q*q/4)+fabsf(p*p*p/27))){
        z=sqrtf(disc);add(r,cubert(-q/2+z)+cubert(-q/2-z)-a/3,lo,hi);
    }else if(p>=0){add(r,-a/3,lo,hi);}
    else{
        float radius=2*sqrtf(-p/3),arg=3*q/(p*radius),angle;int k;
        if(arg>1)arg=1;if(arg< -1)arg=-1;angle=acosf(arg)/3;
        for(k=0;k<3;k++)add(r,radius*cosf(angle-2.09439510239f*k)-a/3,lo,hi);
    }
}
void solve_roots(const Expr *e,float v[26],int var,float lo,float hi,Roots *r,SolveProgress progress){
    int i,j;float old=v[var],step,x,prev,f,px;
    memset(r,0,sizeof(*r));r->degree=-1;
    if(!isfinite(lo)||!isfinite(hi)||lo>=hi)return;
    r->degree=expr_polynomial(e,v,var,r->coef);
    if(r->degree>=0){polynomial(r,lo,hi);v[var]=old;return;}
    step=(hi-lo)/512;px=lo;prev=value(e,v,var,lo);
    for(i=0;i<=512;i++){
        if(progress&&i%8==0&&!progress(i,512)){r->cancelled=true;break;}
        x=lo+i*step;f=value(e,v,var,x);
        if(isfinite(f)&&f==0)add(r,x,lo,hi);
        if(i&&isfinite(f)&&isfinite(prev)&&((f<0)!=(prev<0))){
            float a=px,b=x,fa=prev,mid=x,fm=f;
            for(j=0;j<35;j++){
                mid=(a+b)/2;fm=value(e,v,var,mid);
                if(!isfinite(fm))break;
                if((fm<0)==(fa<0)){a=mid;fa=fm;}else b=mid;
            }
            /* Reject poles, which also change sign. Verify finite residual. */
            if(isfinite(fm)&&fabsf(fm)<1e-4f)add(r,mid,lo,hi);
        }
        /* Newton seeds catch repeated roots that do not change sign. */
        if(i%8==0&&isfinite(f)){
            float t=x,ft=f;
            for(j=0;j<45;j++){
                float h=0.00001f*(1+fabsf(t)),df,next;
                df=(value(e,v,var,t+h)-value(e,v,var,t-h))/(2*h);
                if(!isfinite(df)||df==0)break;
                next=t-ft/df;if(!isfinite(next)||next<lo||next>hi)break;
                t=next;ft=value(e,v,var,t);
                if(!isfinite(ft))break;
                if(ft==0)break;
            }
            if(isfinite(ft)&&fabsf(ft)<1e-7f){
                /* Flat powers need tighter position convergence than residual alone. */
                for(j=0;j<12;j++){
                    float h=0.000001f*(1+fabsf(t));
                    float df=(value(e,v,var,t+h)-value(e,v,var,t-h))/(2*h);
                    float next=t-ft/df;
                    if(!isfinite(next)||next<lo||next>hi||df==0)break;
                    t=next;ft=value(e,v,var,t);
                }
                if(isfinite(ft)&&fabsf(ft)<1e-7f)add(r,t,lo,hi);
            }
        }
        px=x;prev=f;
    }
    v[var]=old;
}
int solve_linear(const float in[3][4],int n,float result[3]){
    float a[3][4],scale;int i,j,k,row=0,p;
    memcpy(a,in,sizeof(a));if(n<2||n>3)return -1;
    /* Normalize rows before elimination so pivot tolerance is scale independent. */
    for(i=0;i<n;i++){
        scale=0;for(j=0;j<n;j++)if(fabsf(a[i][j])>scale)scale=fabsf(a[i][j]);
        if(scale>0)for(j=0;j<=n;j++)a[i][j]/=scale;
    }
    for(k=0;k<n;k++){
        float best=0;
        p=row;for(i=row;i<n;i++)if(fabsf(a[i][k])>best){best=fabsf(a[i][k]);p=i;}
        if(best<1e-6f)continue;
        for(j=0;j<=n;j++){float t=a[p][j];a[p][j]=a[row][j];a[row][j]=t;}
        /* Native -Oz QA exposed a mutable-pivot reciprocal miscompile without volatile. */
        { volatile float divisor=a[row][k];for(j=k;j<=n;j++)a[row][j]=a[row][j]/divisor; }
        for(i=0;i<n;i++)if(i!=row){scale=a[i][k];for(j=k;j<=n;j++)a[i][j]-=scale*a[row][j];}
        row++;
    }
    for(i=row;i<n;i++)if(fabsf(a[i][n])>1e-5f)return -1;
    if(row<n)return 0;
    for(i=0;i<n;i++)result[i]=a[i][n];return 1;
}
