#include "ui.h"
#include "expr.h"
#include "native.h"
#include <graphx.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "display.h"
#include "cozette.h"
static int lastkey;static clock_t pressed,nextkey;
void ui_begin(void){
    static const uint16_t colors[]={
        gfx_RGBTo1555(16,20,24),gfx_RGBTo1555(48,52,56),
        gfx_RGBTo1555(112,116,120),gfx_RGBTo1555(218,220,222),
        gfx_RGBTo1555(255,255,255),gfx_RGBTo1555(242,243,244),
        gfx_RGBTo1555(72,108,124),gfx_RGBTo1555(136,136,136),
        gfx_RGBTo1555(24,88,192),gfx_RGBTo1555(14,42,72)};
#ifndef BUILD_SOLVE
    static const uint16_t graph_colors[]={
        gfx_RGBTo1555(14,42,72),gfx_RGBTo1555(44,62,78),
        gfx_RGBTo1555(106,122,136),gfx_RGBTo1555(219,229,236),
        gfx_RGBTo1555(255,255,255),gfx_RGBTo1555(239,245,250),
        gfx_RGBTo1555(204,78,12),gfx_RGBTo1555(0,133,105),
        gfx_RGBTo1555(24,88,192),gfx_RGBTo1555(14,42,72)};
#endif
    gfx_Begin();
#ifdef BUILD_SOLVE
    gfx_SetPalette(colors,sizeof(colors),0);
#else
    (void)colors;gfx_SetPalette(graph_colors,sizeof(graph_colors),0);
#endif
    gfx_SetDrawBuffer();display_begin();
}
void ui_end(void){display_end();gfx_End();}
void present(void){display_present();}
void rect(int x,int y,int w,int h,uint8_t c){
    if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
    if(x+w>320)w=320-x;if(y+h>240)h=240-y;
    if(w>0&&h>0)display_rect(x,y,w,h,c);
}
void line(int x,int y,int xx,int yy,uint8_t c){display_line(x,y,xx,yy,0,240,c);}
void text(int x,int y,const char*s,uint8_t c){
    uint8_t (*buf)[240]=display_pixels();int r,k;
    for(;*s;s++,x+=6){
        unsigned char ch=*s;if(x>=320)break;if(ch<32||ch>126)ch='?';
        for(r=0;r<13;r++)if(y+r>=0&&y+r<240){
            uint8_t bits=cozette[ch-32][r];
            for(k=0;k<6;k++)if(x+k>=0&&x+k<320&&(bits&(128>>k)))buf[x+k][y+r]=c;
        }
    }
}
void chrome(const char*title,const char*right,const char*hint){
    rect(0,0,320,240,PAPER);rect(0,0,320,26,INK);text(10,6,title,PAPER);
    if(right)text(310-6*strlen(right),6,right,LINE);
    rect(0,218,320,22,WASH);line(0,217,319,217,LINE);if(hint)text(8,222,hint,DARK);
}
void release_keys(void){do{kb_Scan();}while(kb_AnyKey());lastkey=0;}
int key(void){
    int g,b,k=0;clock_t now=clock();kb_Scan();
    for(g=1;g<=7&&!k;g++)for(b=0;b<8;b++)if(kb_Data[g]&(1<<b)){k=(g<<8)|(1<<b);break;}
    if(!k){lastkey=0;return 0;}
    if(k!=lastkey){lastkey=k;pressed=now;nextkey=now+CLOCKS_PER_SEC/3;return k;}
    if(now<nextkey)return 0;nextkey=now+CLOCKS_PER_SEC/40;
    return k;
}
int held_pixels(void){
    clock_t t=clock()-pressed;
    return t>CLOCKS_PER_SEC?12:t>CLOCKS_PER_SEC/2?6:3;
}
void note(const char *title,const char *message){
    chrome(title,NULL,"ENTER / CLEAR  back");text(12,65,message,INK);present();release_keys();
    for(;;){int k=key();if(k==kb_KeyEnter||k==kb_KeyClear||k==kb_KeyMode)break;}
    release_keys();
}
int menu(const char *title,const char *const *items,int n,int sel,const char *hint){
    int top=0;bool dirty=true;release_keys();
    for(;;){
        if(sel<top)top=sel;if(sel>=top+7)top=sel-6;
        if(dirty){
            int i;char num[8];
            chrome(title,NULL,hint?hint:"UP/DOWN  choose   ENTER  open   CLEAR  back");
            for(i=top;i<n&&i<top+7;i++){
                int y=34+(i-top)*25;
                if(i==sel)rect(6,y-1,308,23,WASH);
                sprintf(num,"%d",i+1);text(12,y+3,num,MID);text(34,y+3,items[i],i==sel?INK:DARK);
                if(i==sel)rect(6,y-1,2,23,INK);
            }
            if(n>7){char pos[20];sprintf(pos,"%d/%d",sel+1,n);text(274,201,pos,MID);}
            present();dirty=false;
        }
        int k=key();if(!k)continue;
        if(k==kb_KeyClear||k==kb_KeyMode){release_keys();return -1;}
        if(k==kb_KeyUp){sel=(sel+n-1)%n;dirty=true;}
        if(k==kb_KeyDown){sel=(sel+1)%n;dirty=true;}
        if(k==kb_KeyEnter){release_keys();return sel;}
    }
}
static const char *token(int k){
    switch(k){
    case kb_Key0:return "0";case kb_Key1:return "1";case kb_Key2:return "2";
    case kb_Key3:return "3";case kb_Key4:return "4";case kb_Key5:return "5";
    case kb_Key6:return "6";case kb_Key7:return "7";case kb_Key8:return "8";
    case kb_Key9:return "9";case kb_KeyDecPnt:return ".";case kb_KeyChs:return "-";
    case kb_KeyAdd:return "+";case kb_KeySub:return "-";case kb_KeyMul:return "*";
    case kb_KeyDiv:return "/";case kb_KeyPower:return "^";case kb_KeyLParen:return "(";
    case kb_KeyRParen:return ")";case kb_KeyGraphVar:return "x";case kb_KeySin:return "sin(";
    case kb_KeyCos:return "cos(";case kb_KeyTan:return "tan(";case kb_KeyLn:return "ln(";
    case kb_KeyLog:return "log(";case kb_KeySquare:return "^2";case kb_KeyRecip:return "sqrt(";
    case kb_KeySto:return "=";
    }return NULL;
}
static char alpha_char(int k){
    switch(k){
    case kb_KeyMath:return 'a';case kb_KeyApps:return 'b';case kb_KeyPrgm:return 'c';
    case kb_KeyRecip:return 'd';case kb_KeySin:return 'e';case kb_KeyCos:return 'f';
    case kb_KeyTan:return 'g';case kb_KeyPower:return 'h';case kb_KeySquare:return 'i';
    case kb_KeyComma:return 'j';case kb_KeyLParen:return 'k';case kb_KeyRParen:return 'l';
    case kb_KeyDiv:return 'm';case kb_KeyLog:return 'n';case kb_Key7:return 'o';
    case kb_Key8:return 'p';case kb_Key9:return 'q';case kb_KeyMul:return 'r';
    case kb_KeyLn:return 's';case kb_Key4:return 't';case kb_Key5:return 'u';
    case kb_Key6:return 'v';case kb_KeySub:return 'w';case kb_KeySto:return 'x';
    case kb_Key1:return 'y';case kb_Key2:return 'z';
    }return 0;
}
static bool edit_impl(const char *title,char *value,int max,bool literal){
    char s[EXPR_TEXT+1],err[50]="";int pos,scroll=0;bool alpha=false,dirty=true;
    strncpy(s,value,EXPR_TEXT);s[EXPR_TEXT]=0;pos=strlen(s);release_keys();
    for(;;){
        if(pos<scroll)scroll=pos;if(pos>scroll+47)scroll=pos-47;
        if(dirty){
            char shown[49],status[50];strncpy(shown,s+scroll,48);shown[48]=0;
            chrome(title,alpha?"ALPHA":"RAD","ENTER  save   MODE  cancel   MATH  symbols");
            text(12,43,literal?"TEXT (blank removes label)":"EXPRESSION",MID);rect(8,66,304,35,WASH);text(12,76,shown,INK);
            line(12+(pos-scroll)*6,91,17+(pos-scroll)*6,91,INK);
            text(12,115,"X,T  x     STO  =     DEL  erase",DARK);
            text(12,134,literal?"COMMA  space   ALPHA + letter key":"sin/cos/tan  ln/log  x^2  sqrt",DARK);
            text(12,153,"ALPHA + letter key for variables",MID);
            sprintf(status,"%d/%d characters",strlen(s),max);text(12,182,err[0]?err:status,err[0]?INK:MID);
            present();dirty=false;
        }
        int k=key();const char *t=NULL;char letter[2]={0};int n=strlen(s),len;
        if(!k)continue;
        if(k==kb_KeyMode){release_keys();return false;}
        if(k==kb_KeyEnter){
            Expr e;if(!n){value[0]=0;release_keys();return true;}
            if(!literal&&!expr_compile(&e,s)){sprintf(err,"Syntax error at character %u",e.error);dirty=true;continue;}
            strcpy(value,s);release_keys();return true;
        }
        if(k==kb_KeyAlpha){alpha=!alpha;dirty=true;continue;}
        if(alpha){letter[0]=alpha_char(k);t=letter[0]?letter:NULL;alpha=false;}
        else if(k==kb_KeyLeft){if(pos)pos--;dirty=true;continue;}
        else if(k==kb_KeyRight){if(pos<n)pos++;dirty=true;continue;}
        else if(k==kb_KeyClear){s[0]=0;pos=0;dirty=true;err[0]=0;continue;}
        else if(k==kb_KeyDel){
            if(pos>0){memmove(s+pos-1,s+pos,n-pos+1);pos--;}dirty=true;err[0]=0;continue;
        }else if(literal&&k==kb_KeyComma)t=" ";
        else if(k==kb_KeyMath||k==kb_Key2nd){
            static const char *const ts[]={"sqrt(","abs(","pi","e","exp(","=","a","b","c","x","y","z"};
            int choice=menu("INSERT SYMBOL",ts,12,0,NULL);
            if(choice>=0)t=ts[choice];dirty=true;
        }else t=token(k);
        if(t&&(len=strlen(t))&&n+len<=max){
            memmove(s+pos+len,s+pos,n-pos+1);memcpy(s+pos,t,len);pos+=len;err[0]=0;dirty=true;
        }else if(t){strcpy(err,"Expression is full");dirty=true;}
    }
}
bool edit(const char *title,char *value,int max){return native_edit(title,value,max);}
bool edit_text(const char *title,char *value,int max){return edit_impl(title,value,max,true);}
bool number(const char *title,float *v){
    char s[EXPR_TEXT+1];Expr e;float vars[26]={0},r;
    format(s,*v);
    for(;;){
        if(!edit(title,s,EXPR_TEXT))return false;
        if(expr_compile(&e,s)&&(r=expr_eval(&e,vars),isfinite(r))){*v=r;return true;}
        note("NUMBER REQUIRED","Enter a finite numeric expression.");
    }
}
