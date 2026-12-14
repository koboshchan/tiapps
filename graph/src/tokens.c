#include "tokens.h"
#include <string.h>
#include <ctype.h>
/* Values checked against CEdev v15 ti/tokens.h. Supported math is deliberately
 * bounded. Unknown OS commands, lists, strings, assignments, etc. are rejected,
 * never passed to the OS evaluator. Fractions use the OS fraction-slash token. */
typedef struct {uint16_t code;const char *text;} Token;
static const Token table[]={
 {0x0c,"^(-1)"},{0x0d,"^2"},{0x0f,"^3"},{0x10,"("},{0x11,")"},
 {0x29," "},{0x3a,"."},{0x3b,"e"},{0x6a,"="},{0x70,"+"},{0x71,"-"},
 {0x82,"*"},{0x83,"/"},{0xac,"pi"},{0xb0,"-"},{0xb2,"abs("},
 {0xbb31,"exp(1)"},{0xbc,"sqrt("},{0xbd,"cbrt("},{0xbe,"ln("},{0xbf,"exp("},
 {0xc0,"log("},{0xc1,"10^("},{0xc2,"sin("},{0xc3,"asin("},
 {0xc4,"cos("},{0xc5,"acos("},{0xc6,"tan("},{0xc7,"atan("},
 {0xf0,"^"},{0xef2e,"/"}
};
size_t token_width(const uint8_t *p,size_t n){
 if(!n)return 0;
 return p[0]==0xbb||p[0]==0xef||p[0]==0x5c||p[0]==0x5d||p[0]==0x5e||p[0]==0x60||p[0]==0x61||p[0]==0x62||p[0]==0x63||p[0]==0x7e?(n>1?2:0):1;
}
static bool append(char *out,size_t *len,size_t cap,const char *s){
 size_t n=strlen(s);if(*len+n>=cap)return false;memcpy(out+*len,s,n+1);*len+=n;return true;
}
bool tokens_decode(const uint8_t *p,size_t n,char *out,size_t cap){
 size_t i=0,len=0,j;int depth=0;bool exponent=false;
 if(!cap)return false;out[0]=0;
 while(i<n){
  size_t w=token_width(p+i,n-i);uint16_t code;const char *s=NULL;char letter[4]={0};
  if(!w)return false;code=w==2?((uint16_t)p[i]<<8)|p[i+1]:p[i];i+=w;
  if(code>=0x30&&code<=0x39){letter[0]=(char)code;s=letter;}
  else if(code>=0x41&&code<=0x5a){
   /* E is a real OS variable, unlike lowercase Euler e / exponent notation. */
   if(code==0x45)s="(E)";else {letter[0]=(char)code;s=letter;}
  }else for(j=0;j<sizeof(table)/sizeof(*table);j++)if(table[j].code==code){s=table[j].text;break;}
  if(!s)return false;
  if(code==0x6a){while(depth>0){if(!append(out,&len,cap,")"))return false;depth--;}}
  if(code==0x3b)exponent=true;
  else if(exponent&&code==0xb0)s="-";
  else if(code!=0x29)exponent=false;
  for(j=0;s[j];j++){if(s[j]=='(')depth++;else if(s[j]==')'){if(!depth)return false;depth--;}}
  if(!append(out,&len,cap,s))return false;
 }
 /* Like TI input, a final ')' may be omitted, on either side of '='. */
 while(depth-->0)if(!append(out,&len,cap,")"))return false;
 return true;
}
bool tokens_encode(const char *s,uint8_t *out,size_t *len,size_t cap){
 size_t n=0,i,j;
 for(i=0;s[i];){
  uint16_t code=0;size_t used=1,best=0;
  for(j=0;j<sizeof(table)/sizeof(*table);j++){
   size_t k=strlen(table[j].text);
   if(k>best&&!strncmp(s+i,table[j].text,k)){best=k;code=table[j].code;used=k;}
  }
  if(isalpha((unsigned char)s[i])&&!best){code=toupper((unsigned char)s[i]);}
  if(s[i]>='0'&&s[i]<='9')code=s[i];
  /* A bare lowercase e is Euler's constant, never OS variable E. */
  if(s[i]=='e'&&used==1)code=i&&isdigit((unsigned char)s[i-1])&&(isdigit((unsigned char)s[i+1])||s[i+1]=='-'||s[i+1]=='+')?0x3b:0xbb31;
  if(s[i]=='-'&&used==1&&(i==0||strchr("(=+*/^-",s[i-1])))code=0xb0;
  if(s[i]=='E'&&used==1)code=0x45;
  if(!code||n+(code>255?2:1)>cap)return false;
  if(code>255)out[n++]=code>>8;out[n++]=code&255;i+=used;
 }
 *len=n;return true;
}
