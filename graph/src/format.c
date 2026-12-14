#include <math.h>
#include <stdio.h>
#include <string.h>
/* CEdev nanoprintf treats %g as fixed-point. Bound every result to 19 bytes. */
void format(char*out,float value){
    float a=fabsf(value),v=value;int exponent=0,precision=5;
    if(!isfinite(value)){strcpy(out,"undefined");return;}
    if(value==0){strcpy(out,"0");return;}
    exponent=(int)floorf(log10f(a));
    if(a>=1e7f||a<1e-4f){
        /* Repeated scaling also works for the smallest subnormal float. */
        v=value;exponent=0;
        while(fabsf(v)>=10){v/=10;exponent++;}
        while(fabsf(v)<1){v*=10;exponent--;}
        snprintf(out,20,"%.5f",(double)v);
    }else{
        precision=5-exponent;if(precision<0)precision=0;if(precision>10)precision=10;
        snprintf(out,20,"%.*f",precision,(double)value);
    }
    if(strchr(out,'.')){
        int n=strlen(out);while(n&&out[n-1]=='0')out[--n]=0;
        if(n&&out[n-1]=='.')out[n-1]=0;
    }
    if(a>=1e7f||a<1e-4f){int n=strlen(out);snprintf(out+n,20-n,"e%d",exponent);}
}
