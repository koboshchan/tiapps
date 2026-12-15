#ifndef BUILD_SOLVE
#include "ui.h"
#include "expr.h"
#include "solve.h"
#include "native.h"
#include <graphx.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define LEFT 42
#define RIGHT 277
#define WIDTH (RIGHT-LEFT+1)
#define LAST (WIDTH-1)
#define GTOP 59
#define GBOT 179
#define GH (GBOT-GTOP)
static Expr funcs[3];
static char equations[3][EXPR_TEXT+1]={"sin(x)","0.1x^2-2",""};
static bool enabled[3]={true,true,false},trace_mode;
static bool legend_visible=true,notes_visible=true;
static char axis_names[2][13];
typedef struct {float x,y;char text[21];} Annotation;
static Annotation notes[4];
static int note_count;
static int16_t pixels[3][WIDTH];
static int clipleft=0,clipright=LAST,cliptop=GTOP,clipbottom=GBOT;
static float values[3][WIDTH],vars[26],cx,cy,spanx=20,spany=12;
static int selected,trace_col=WIDTH/2,ready_cols;
static float trace_x,trace_y;static bool exact_trace;
static const uint8_t curve_colors[3]={CURVE1,CURVE2,CURVE3};
static float x_at(int col){return cx+((float)col/LAST-.5f)*spanx;}
static float evaluate(int fn,float x){vars[23]=x;return expr_eval(&funcs[fn],vars);}
static int y_screen(float y){
    float p=GBOT-(y-cy+spany/2)*GH/spany;
    if(!isfinite(p))return -32000;if(p< -30000)return -30000;if(p>30000)return 30000;
    return (int)p;
}
static void segment(int x0,int y0,int x1,int y1,uint8_t c){
    if(x0<clipleft||x1>clipright){
        if(x1<clipleft||x0>clipright)return;
        if(x0<clipleft){y0+=(long)(y1-y0)*(clipleft-x0)/(x1-x0);x0=clipleft;}
        if(x1>clipright){y1=y0+(long)(y1-y0)*(clipright-x0)/(x1-x0);x1=clipright;}
    }
    if((y0<cliptop&&y1<cliptop)||(y0>clipbottom&&y1>clipbottom))return;
    if(y0<cliptop||y0>clipbottom){int y=y0<cliptop?cliptop:clipbottom;x0+=(int)((long)(x1-x0)*(y-y0)/(y1-y0));y0=y;}
    if(y1<cliptop||y1>clipbottom){int y=y1<cliptop?cliptop:clipbottom;x1=x0+(int)((long)(x1-x0)*(y-y0)/(y1-y0));y1=y;}
    line(x0+LEFT,y0,x1+LEFT,y1,c);
}
static void project(void){
    int i,j;for(j=0;j<3;j++)if(enabled[j])for(i=0;i<WIDTH;i++)pixels[j][i]=y_screen(values[j][i]);
}
static float grid_step(float span){
    float base=powf(10,floorf(log10f(span/7))),q=span/(7*base);
    return (q>5?10:q>2?5:q>1?2:1)*base;
}
static void plot_region(int left,int right,int top,int bottom){
    int i,j,px,py;float step,v,lo;
    clipleft=left;clipright=right;cliptop=top;clipbottom=bottom;
    rect(left+LEFT,top,right-left+1,bottom-top+1,PAPER);
    step=grid_step(spanx);lo=cx-spanx/2;
    for(i=0,v=ceilf(lo/step)*step;i<12&&v<=lo+spanx;i++,v+=step){
        px=(v-lo)*LAST/spanx;if(px>=clipleft&&px<=clipright)rect(px+LEFT,cliptop,1,clipbottom-cliptop+1,LINE);
    }
    step=grid_step(spany);lo=cy-spany/2;
    for(i=0,v=ceilf(lo/step)*step;i<12&&v<=lo+spany;i++,v+=step){
        py=y_screen(v);if(py>=cliptop&&py<=clipbottom)rect(clipleft+LEFT,py,clipright-clipleft+1,1,LINE);
    }
    if(cx-spanx/2<=0&&cx+spanx/2>=0){px=(.5f-cx/spanx)*LAST;if(px>=clipleft&&px<=clipright)rect(px+LEFT,cliptop,1,clipbottom-cliptop+1,MID);}
    if(cy-spany/2<=0&&cy+spany/2>=0){py=y_screen(0);if(py>=cliptop&&py<=clipbottom)rect(clipleft+LEFT,py,clipright-clipleft+1,1,MID);}
    for(j=0;j<3;j++)if(enabled[j]){
        int first=clipleft?clipleft:1,last=clipright+1;
        if(last>ready_cols)last=ready_cols;
        for(i=first;i<last;i++){
            int p0=pixels[j][i-1],p1=pixels[j][i];
            if(p0==-32000||p1==-32000||abs(p1-p0)>GH*1.2f)continue;
            segment(i-1,p0,i,p1,curve_colors[j]);
        }
    }

    clipleft=0;clipright=LAST;cliptop=GTOP;clipbottom=GBOT;
}
static void tick_format(char *out,float v){
    char *end;float av=fabsf(v);
    if(av && (av>=10000 || av<.001f)){
        int exponent=(int)floorf(log10f(av));float mantissa=v/powf(10,exponent);
        if(fabsf(mantissa)>=9.5f){mantissa/=10;exponent++;}
        snprintf(out,20,"%.0fe%d",mantissa,exponent);return;
    }
    snprintf(out,20,av>=100? "%.0f":av>=10? "%.1f":"%.2f",v);
    end=out+strlen(out)-1;
    if(strchr(out,'.')){while(end>out&&*end=='0')*end--=0;if(*end=='.')*end=0;}
    if(!strcmp(out,"-0"))strcpy(out,"0");
}
static void edge_ticks(void){
    float step,v,lo;int i,px,py,last=-100;char a[20];
    rect(0,GTOP-15,320,15,PAPER);rect(0,GBOT+1,320,15,PAPER);
    rect(0,GTOP,LEFT,GH+1,PAPER);rect(RIGHT+1,GTOP,319-RIGHT,GH+1,PAPER);
    step=grid_step(spanx);lo=cx-spanx/2;
    for(i=0,v=ceilf(lo/step)*step;i<12&&v<=lo+spanx;i++,v+=step){
        int tx,w;px=LEFT+(v-lo)*LAST/spanx;tick_format(a,v);w=strlen(a)*6;tx=px-w/2;
        if(tx<LEFT-10)tx=LEFT-10;if(tx+w>RIGHT+11)tx=RIGHT+11-w;
        if(tx<last+8)continue;
        text(tx,GTOP-15,a,MID);text(tx,GBOT+2,a,MID);last=tx+w;
        rect(px,GTOP-2,1,2,MID);rect(px,GBOT+1,1,2,MID);
    }
    step=grid_step(spany);lo=cy-spany/2;last=1000;
    for(i=0,v=ceilf(lo/step)*step;i<12&&v<=lo+spany;i++,v+=step){
        py=y_screen(v);if(py<GTOP+6||py>GBOT-6||last-py<17)continue;
        tick_format(a,v);text(LEFT-4-strlen(a)*6,py-6,a,MID);text(RIGHT+5,py-6,a,MID);
        rect(LEFT-2,py,2,1,MID);rect(RIGHT+1,py,2,1,MID);last=py;
    }
}
static void legend(void){
    int j,row=0,n=0,x=RIGHT-109,y=GTOP+4;char label[20];
    if(!legend_visible)return;
    for(j=0;j<3;j++)if(enabled[j])n++;
    if(!n)return;
    rect(x,y,106,n*15+5,LINE);rect(x+1,y+1,104,n*15+3,PAPER);
    for(j=0;j<3;j++)if(enabled[j]){
        rect(x+5,y+6+row*15,7,7,curve_colors[j]);
        snprintf(label,sizeof(label),"Y%d=%.12s",j+1,equations[j]);
        text(x+16,y+2+row*15,label,curve_colors[j]);row++;
    }
}
static bool has_labels(void){return axis_names[0][0]||axis_names[1][0]||(notes_visible&&note_count);}
static void graph_labels(void){
    int i,x,y,w;
    if(axis_names[0][0]){
        y=y_screen(0)-15;if(y<GTOP+2)y=GTOP+2;if(y>GBOT-14)y=GBOT-14;
        w=strlen(axis_names[0])*6;x=RIGHT-w-3;rect(x-1,y,w+2,13,PAPER);text(x,y,axis_names[0],INK);
    }
    if(axis_names[1][0]){
        x=LEFT+(.5f-cx/spanx)*LAST+4;w=strlen(axis_names[1])*6;
        if(x<LEFT+2)x=LEFT+2;if(x>RIGHT-w-2)x=RIGHT-w-2;
        rect(x-1,GTOP+2,w+2,13,PAPER);text(x,GTOP+2,axis_names[1],INK);
    }
    if(notes_visible)for(i=0;i<note_count;i++){
        float fx=(notes[i].x-cx+spanx/2)*LAST/spanx;
        int tx,ty;
        if(!isfinite(fx)||fx<0||fx>LAST)continue;
        x=LEFT+(int)fx;y=y_screen(notes[i].y);
        if(y<GTOP||y>GBOT)continue;
        w=strlen(notes[i].text)*6;tx=x+6;ty=y-14;
        if(tx+w>RIGHT)tx=x-w-5;if(tx<LEFT)tx=LEFT;
        if(ty<GTOP)ty=y+4;if(ty+13>GBOT)ty=GBOT-13;
        rect(x-1,y-1,3,3,INK);rect(tx-1,ty,w+2,13,PAPER);text(tx,ty,notes[i].text,INK);
    }
}
static void label_tools(void){
    static const char *const items[]={"X axis name","Y axis name","Add pinned text","Edit / remove pinned text","Show / hide pinned text"};
    int choice=menu("LABELS AND NOTES",items,5,0,NULL),i;
    if(choice<0)return;
    if(choice<2){edit_text(choice?"Y AXIS NAME":"X AXIS NAME",axis_names[choice],12);return;}
    if(choice==4){notes_visible=!notes_visible;return;}
    if(choice==2){
        Annotation a;memset(&a,0,sizeof(a));
        if(note_count==4){note("PINNED TEXT","Four notes maximum. Edit or remove one.");return;}
        a.x=trace_mode?(exact_trace?trace_x:x_at(trace_col)):cx;
        a.y=trace_mode?evaluate(selected,a.x):cy;if(!isfinite(a.y))a.y=cy;
        if(!edit_text("NOTE TEXT",a.text,20)||!a.text[0])return;
        if(!number("PIN X",&a.x)||!number("PIN Y",&a.y))return;
        notes[note_count++]=a;notes_visible=true;return;
    }
    if(!note_count){note("PINNED TEXT","No notes yet. Choose Add pinned text.");return;}
    {const char *labels[4];for(i=0;i<note_count;i++)labels[i]=notes[i].text;
     i=menu("EDIT PINNED TEXT",labels,note_count,0,"Blank text removes note. CLEAR back");}
    if(i>=0){Annotation a=notes[i];
        if(!edit_text("NOTE TEXT",a.text,20))return;
        if(!a.text[0]){memmove(notes+i,notes+i+1,(note_count-i-1)*sizeof(Annotation));note_count--;return;}
        if(number("PIN X",&a.x)&&number("PIN Y",&a.y))notes[i]=a;
    }
}
static void graph_draw(void){
    char a[40],b[40],c[25],d[25],s[120];int i,px,py;
    chrome("GRAPH",trace_mode?"TRACE":"RAD","Y= edit  TRACE  +/- zoom  STAT legend");
    sprintf(s,"Y%d  %.44s",selected+1,equations[selected]);rect(8,31,4,9,curve_colors[selected]);text(17,29,s,curve_colors[selected]);
    plot_region(0,LAST,GTOP,GBOT);
    edge_ticks();legend();graph_labels();
    if(trace_mode){
        float x=exact_trace?trace_x:x_at(trace_col),y=exact_trace?trace_y:evaluate(selected,x);
        px=(x-cx+spanx/2)*LAST/spanx;py=y_screen(y);
        if(px>=0&&px<WIDTH){
            for(i=GTOP;i<GBOT;i+=4)line(px+LEFT,i,px+LEFT,i+1,MID);
            if(py>=GTOP&&py<=GBOT){rect(px+LEFT-3,py-3,7,7,curve_colors[selected]);rect(px+LEFT-1,py-1,3,3,PAPER);}
        }
        format(a,x);format(b,y);sprintf(s,"x %s    y %s",a,b);text(8,199,s,INK);
    }else{
        format(a,cx-spanx/2);format(b,cx+spanx/2);format(c,cy-spany/2);format(d,cy+spany/2);sprintf(s,"x [%s,%s]  y [%s,%s]",a,b,c,d);text(8,199,s,DARK);
        if(ready_cols<WIDTH)text(260,199,"drawing",MID);
    }
    present();
}
static void calculate(int from,int to){
    int i,j;
    for(i=from;i<to;i++)for(j=0;j<3;j++)if(enabled[j]){ values[j][i]=evaluate(j,x_at(i));pixels[j][i]=y_screen(values[j][i]); }
}
static void rebuild(bool progressive){
    int i;ready_cols=0;
    for(i=0;i<WIDTH;i+=64){
        int end=i+64;if(end>WIDTH)end=WIDTH;calculate(i,end);ready_cols=end;
        if(progressive)graph_draw();
    }
    if(!progressive)graph_draw();
}
static void pan(int dx,int dy){
    int j,i;
    if(dx){
        cx+=dx*spanx/LAST;
        for(j=0;j<3;j++)if(enabled[j]){
            if(dx>0){
                memmove(values[j],values[j]+dx,(WIDTH-dx)*sizeof(float));
                memmove(pixels[j],pixels[j]+dx,(WIDTH-dx)*sizeof(int16_t));
            }else{
                memmove(values[j]-dx,values[j],(WIDTH+dx)*sizeof(float));
                memmove(pixels[j]-dx,pixels[j],(WIDTH+dx)*sizeof(int16_t));
            }
        }
        if(dx>0)calculate(WIDTH-dx,WIDTH);else calculate(0,-dx);
    }
    if(dy){
        cy+=dy*spany/GH;
        for(j=0;j<3;j++)if(enabled[j])for(i=0;i<WIDTH;i++){
            int p=pixels[j][i];if(p==-32000)continue;
            if(p<=-29900||p>=29900)pixels[j][i]=y_screen(values[j][i]);
            else pixels[j][i]=p+dy;
        }
    }
    exact_trace=false;
    if(trace_mode||has_labels()){graph_draw();return;}
    {
        uint8_t *back=(uint8_t*)gfx_vbuffer;
        const uint8_t *front=back==gfx_vram?gfx_vram+76800:gfx_vram;
        int top=dy>0?GTOP+dy:GTOP,bottom=dy<0?GBOT+dy:GBOT;
        char a[25],b[25],c[25],d[25],label[120];
        gfx_BlitScreen();
        for(i=0;i<WIDTH;i++)if(i+dx>=0&&i+dx<WIDTH)
            memcpy(back+(unsigned int)(i+LEFT)*240+top,front+(unsigned int)(i+dx+LEFT)*240+top-dy,bottom-top+1);
        if(dx>0)plot_region(WIDTH-dx,LAST,GTOP,GBOT);
        if(dx<0)plot_region(0,-dx-1,GTOP,GBOT);
        if(dy>0)plot_region(0,LAST,GTOP,GTOP+dy-1);
        if(dy<0)plot_region(0,LAST,GBOT+dy+1,GBOT);
        if(legend_visible)plot_region(WIDTH-126,LAST,GTOP,GTOP+66);
        edge_ticks();legend();
        rect(0,194,320,23,PAPER);
        format(a,cx-spanx/2);format(b,cx+spanx/2);format(c,cy-spany/2);format(d,cy+spany/2);sprintf(label,"x [%s,%s]  y [%s,%s]",a,b,c,d);text(8,199,label,DARK);
        present();
    }
}
static void zoom(float factor){
    float ax=cx,ay=cy,newx=spanx*factor,newy=spany*factor;
    if(newx<1e-5f||newy<1e-5f||newx>1e12f||newy>1e12f)return;
    if(trace_mode){ax=exact_trace?trace_x:x_at(trace_col);ay=exact_trace?trace_y:evaluate(selected,ax);if(!isfinite(ay))ay=cy;}
    cx=ax+(cx-ax)*factor;cy=ay+(cy-ay)*factor;spanx=newx;spany=newy;exact_trace=false;rebuild(true);
}
static void edit_functions(void){
    int choice=selected;
    for(;;){
        char labels[3][55];const char *items[3];int i;
        for(i=0;i<3;i++){sprintf(labels[i],"Y%d %s %.39s",i+1,enabled[i]?"on ":"off",equations[i]);items[i]=labels[i];}
        choice=menu("FUNCTIONS",items,3,choice,"ENTER edit   CLEAR back");
        if(choice<0)break;selected=choice;
        char draft[EXPR_TEXT+1],title[26];strcpy(draft,equations[choice]);sprintf(title,"Y%d (ENTER saves OS Y=)",choice+1);
        if(edit(title,draft,EXPR_TEXT)){
            if(strchr(draft,'=')){note("FUNCTION REQUIRED","Use an expression, without equals.");continue;}
            if(!native_save_y(choice)){note("SAVE NOT VERIFIED","Check OS Y= before continuing.");continue;}
            strcpy(equations[choice],draft);
            enabled[choice]=draft[0]&&expr_compile(&funcs[choice],draft);
        }
    }exact_trace=false;rebuild(true);
}
static void table(void){
    float start=floorf(cx),step=1;bool dirty=true;
    release_keys();
    for(;;){
        if(dirty){
            int r,j;char a[25],s[60];
            chrome("TABLE","Y1 / Y2 / Y3","UP/DOWN rows   +/- step   CLEAR back");
            text(10,34,"x",MID);text(88,34,"Y1",CURVE1);text(166,34,"Y2",CURVE2);text(244,34,"Y3",CURVE3);
            line(8,51,311,51,LINE);
            for(r=0;r<7;r++){
                float x=start+r*step;format(a,x);text(10,59+r*19,a,INK);
                for(j=0;j<3;j++){if(enabled[j])format(a,evaluate(j,x));else strcpy(a,"-");a[11]=0;text(88+78*j,59+r*19,a,curve_colors[j]);}
            }
            format(a,step);sprintf(s,"step %s",a);text(10,199,s,MID);present();dirty=false;
        }
        int k=key();if(k==kb_KeyClear||k==kb_KeyMode)break;
        if(k==kb_KeyDown){start+=step;dirty=true;}if(k==kb_KeyUp){start-=step;dirty=true;}
        if(k==kb_KeyAdd&&step>1e-5f){step/=2;dirty=true;}
        if(k==kb_KeySub&&step<1e9f){step*=2;dirty=true;}
    }release_keys();graph_draw();
}
static bool progress(int a,int total){
    if(a%64==0){char s[40];sprintf(s,"Scanning %d%%",a*100/total);chrome("ANALYZE",NULL,"CLEAR cancel");text(12,90,s,INK);present();}
    kb_Scan();return !(kb_Data[6]&kb_Clear);
}
static void show_points(const char *title,float *xs,int n){
    char labels[MAX_ROOTS][50];const char *items[MAX_ROOTS];int i,choice;
    if(!n){note(title,"No points found in this window.");return;}
    for(i=0;i<n;i++){
        char a[20],b[20];format(a,xs[i]);format(b,evaluate(selected,xs[i]));
        sprintf(labels[i],"x %s   y %s",a,b);items[i]=labels[i];
    }
    choice=menu(title,items,n,0,"ENTER inspect point   CLEAR back");
    if(choice>=0){
        trace_x=xs[choice];trace_y=evaluate(selected,trace_x);exact_trace=true;trace_mode=true;
        if(trace_y<cy-spany/2||trace_y>cy+spany/2){cy=trace_y;rebuild(false);}
    }
}
static void analyze(void){
    static const char *const options[]={"Zeros / x intercepts","Y intercept (x = 0)","Intersect next function","Local minima","Local maxima"};
    int choice=menu("TRACE ANALYSIS",options,5,0,NULL);float lo=cx-spanx/2,hi=cx+spanx/2;Roots roots;
    if(choice<0)return;
    if(choice==1){
        trace_mode=true;trace_x=0;trace_y=evaluate(selected,0);exact_trace=true;
        if(0<lo||0>hi){cx=0;rebuild(false);}return;
    }
    if(choice==0){solve_roots(&funcs[selected],vars,23,lo,hi,&roots,progress);show_points("ZEROS",roots.x,roots.count);}
    if(choice==2){
        Expr e=funcs[selected];int other=(selected+1)%3,i;
        if(!enabled[other])other=(other+1)%3;
        if(other==selected||!enabled[other]){note("INTERSECTION","Add a second function in Y= first.");return;}
        if(e.count+funcs[other].count+1>EXPR_MAX||e.depth+funcs[other].depth>EXPR_STACK){note("INTERSECTION","Functions too long to combine.");return;}
        for(i=0;i<funcs[other].count;i++)e.code[e.count++]=funcs[other].code[i];
        e.code[e.count++]=(Instr){E_SUB,0,0};
        solve_roots(&e,vars,23,lo,hi,&roots,progress);
        if(roots.identity)note("INTERSECTION","Identical polynomials, overlap everywhere.");
        else show_points("INTERSECTIONS",roots.x,roots.count);
    }
    if(choice==3||choice==4){
        float points[MAX_ROOTS],a=lo,b=lo+(hi-lo)/160,fa=evaluate(selected,a),fb=evaluate(selected,b);int i,n=0;
        for(i=2;i<=160&&n<MAX_ROOTS;i++){
            float c=lo+i*(hi-lo)/160,fc=evaluate(selected,c);
            if(isfinite(fa)&&isfinite(fb)&&isfinite(fc)&&((choice==3&&fb<fa&&fb<fc)||(choice==4&&fb>fa&&fb>fc))){
                float left=a,right=c;int j;
                for(j=0;j<30;j++){
                    float p=left+(right-left)*.381966f,q=left+(right-left)*.618034f;
                    float fp=evaluate(selected,p),fq=evaluate(selected,q);
                    if((fp<fq)==(choice==3))right=q;else left=p;
                }
                points[n++]=(left+right)/2;
            }
            a=b;b=c;fa=fb;fb=fc;
        }
        show_points(choice==3?"LOCAL MINIMA":"LOCAL MAXIMA",points,n);
    }
}
static void fit(void){
    float lo=INFINITY,hi=-INFINITY;int i,j;
    for(j=0;j<3;j++)if(enabled[j])for(i=0;i<WIDTH;i++)if(isfinite(values[j][i])){
        if(values[j][i]<lo)lo=values[j][i];if(values[j][i]>hi)hi=values[j][i];
    }
    if(!isfinite(lo)||!isfinite(hi)||hi-lo>1e12f){note("FIT","No finite bounded values to fit.");return;}
    cy=(hi+lo)/2;spany=fmaxf((hi-lo)*1.2f,1);project();graph_draw();
}
static void box_zoom(void){
    int x=90,y=85,ax=-1,ay=-1;bool dirty=true;release_keys();
    for(;;){
        if(dirty){
            graph_draw();
            /* graph_draw swapped buffers, copy the front only into the free back. */
            gfx_BlitScreen();
            if(ax>=0){line(ax,ay,x,ay,INK);line(ax,ay,ax,y,INK);line(x,ay,x,y,INK);line(ax,y,x,y,INK);}
            line(x-5,y,x+5,y,INK);line(x,y-5,x,y+5,INK);
            rect(0,218,320,22,WASH);text(8,222,ax<0?"ARROWS first corner   ENTER set":"ARROWS opposite corner   ENTER zoom",INK);
            present();dirty=false;
        }
        int k=key(),d=held_pixels();
        if(k==kb_KeyClear||k==kb_KeyMode)break;
        if(k==kb_KeyLeft){x-=d;dirty=true;}if(k==kb_KeyRight){x+=d;dirty=true;}
        if(k==kb_KeyUp){y-=d;dirty=true;}if(k==kb_KeyDown){y+=d;dirty=true;}
        if(x<LEFT)x=LEFT;if(x>RIGHT)x=RIGHT;if(y<GTOP)y=GTOP;if(y>GBOT)y=GBOT;
        if(k==kb_KeyEnter){
            if(ax<0){ax=x;ay=y;dirty=true;release_keys();}
            else if(abs(x-ax)>4&&abs(y-ay)>4){
                cx=x_at((x+ax)/2-LEFT);cy+=((float)(GTOP+GBOT-y-ay)/2)*spany/GH;
                spanx*=fabsf((float)(x-ax))/LAST;spany*=fabsf((float)(y-ay))/GH;exact_trace=false;break;
            }
        }
    }release_keys();rebuild(true);
}
static void window(void){
    float a=cx-spanx/2,b=cx+spanx/2,c=cy-spany/2,d=cy+spany/2;
    if(!number("X MIN",&a)||!number("X MAX",&b)||!number("Y MIN",&c)||!number("Y MAX",&d))return;
    if(b<=a||d<=c||b-a<1e-5f||d-c<1e-5f||b-a>1e12f||d-c>1e12f){note("WINDOW","Use increasing ranges, 1e-5 to 1e12.");return;}
    cx=(a+b)/2;cy=(c+d)/2;spanx=b-a;spany=d-c;exact_trace=false;rebuild(true);
}
int main(void){
    native_prepare();
    int i;bool running=true,unsupported=false;
    for(i=0;i<3;i++){
        bool loaded=native_load_y(i,equations[i],sizeof(equations[i]));
        enabled[i]=loaded&&equations[i][0]&&expr_compile(&funcs[i],equations[i]);
        if(!loaded||(equations[i][0]&&!enabled[i])){unsupported=true;equations[i][0]=0;}
    }
    ui_begin();if(unsupported)note("OS Y= INPUT","Unsupported Y1-Y3 skipped, not changed.");rebuild(true);
    while(running){
        int k=key(),d=held_pixels();
        if(!k)continue;
        if(k==kb_KeyClear){if(trace_mode){trace_mode=false;graph_draw();}else running=false;}
        else if(k==kb_KeyYequ)edit_functions();
        else if(k==kb_KeyStat){legend_visible=!legend_visible;graph_draw();release_keys();}
        else if(k==kb_KeyTrace){trace_mode=!trace_mode;exact_trace=false;graph_draw();release_keys();}
        else if(k==kb_KeyEnter&&trace_mode){analyze();graph_draw();}
        else if(k==kb_KeyAdd)zoom(.8f);
        else if(k==kb_KeySub)zoom(1.25f);
        else if(k==kb_KeyWindow){window();graph_draw();}
        else if(k==kb_KeyLeft||k==kb_KeyRight){
            int dx=k==kb_KeyRight?d:-d;
            if(trace_mode){
                if(exact_trace){trace_col=(trace_x-cx+spanx/2)*LAST/spanx;exact_trace=false;}
                trace_col+=dx;
                if(trace_col<0){pan(-d,0);trace_col=0;}
                if(trace_col>LAST){pan(d,0);trace_col=LAST;}
                graph_draw();
            }else pan(dx,0);
        }else if(k==kb_KeyUp||k==kb_KeyDown){
            if(trace_mode){for(i=1;i<=3;i++){int n=(selected+i)%3;if(enabled[n]){selected=n;break;}}exact_trace=false;graph_draw();release_keys();}
            else pan(0,k==kb_KeyUp?d:-d);
        }else if(k==kb_KeyMode||k==kb_KeyZoom||k==kb_Key2nd){
            static const char *const tools[]={"Standard window","Fit Y to functions","Zoom box","Table of values","Trace analysis","Edit functions","Help / controls","Axis names / pinned text"};
            int choice=menu("GRAPH TOOLS",tools,8,0,NULL);
            if(choice==0){cx=cy=0;spanx=20;spany=12;exact_trace=false;rebuild(true);}
            if(choice==1)fit();if(choice==2)box_zoom();if(choice==3)table();
            if(choice==4)analyze();if(choice==5)edit_functions();
            if(choice==7)label_tools();
            if(choice==6)note("GRAPH CONTROLS","Arrows pan. STAT legend. TRACE + ENTER.");
            graph_draw();
        }
    }
    release_keys();ui_end();return 0;
}
#endif
