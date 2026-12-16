/*
 * CE Notes. Read-only viewer for version 1 KNOTE1 metadata and KNC1 display lists.
 * All little-endian fields are decoded explicitly (eZ80 int is 24-bit).
 */
#include <graphx.h>
#include <fileioc.h>
#include <keypadc.h>
#include <ti/getcsc.h>
#include <sys/timers.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include "scroll.h"
#include "display.h"
#include "cozette.h"
#ifdef __ez80__
#include <uplink.h>
#endif

#define MAX_NOTES 64
#define MAX_CHUNKS 32
#define META_HEADER 76
#define TOP 32
#define BOTTOM 218
#define VIEW_H (BOTTOM-TOP)
enum { INK, ACCENT, MUTED, RULE, PAPER, CODEBG, BLUE, GREEN, RED, PURPLE };
typedef struct { char name[9], title[64]; } Note;
typedef struct { const uint8_t *data; uint16_t size; } Chunk;
static Note notes[MAX_NOTES];
static Chunk chunks[MAX_CHUNKS];
static uint8_t count, nchunks;
static uint16_t doc_height, doc_width;
static int sx, sy;
static char error_text[64];
static int clip_top=0,clip_bottom=240;
/* Bounded optional cache. Large notes retain a streaming fallback. */
#define MAX_CACHED_OPS 2048
typedef struct {
    const uint8_t *payload;
    uint16_t top, bottom;
    uint8_t kind;
} CachedOp;
static CachedOp op_cache[MAX_CACHED_OPS];
static unsigned int cached_ops;
static bool cache_complete, frame_valid;
static int previous_sx, previous_sy;

static uint16_t u16(const uint8_t *p) { return (uint16_t)p[0] | (uint16_t)p[1]<<8; }
static uint32_t u32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static uint32_t crc32(const uint8_t *p, uint16_t n) {
    uint32_t crc=0xFFFFFFFFUL;
    static const uint32_t table[16] = {
      0x00000000UL,0x1DB71064UL,0x3B6E20C8UL,0x26D930ACUL,
      0x76DC4190UL,0x6B6B51F4UL,0x4DB26158UL,0x5005713CUL,
      0xEDB88320UL,0xF00F9344UL,0xD6D6A3E8UL,0xCB61B38CUL,
      0x9B64C2B0UL,0x86D3D2D4UL,0xA00AE278UL,0xBDBDF21CUL
    };
    while(n--) {
        crc ^= *p++;
        crc=(crc>>4)^table[crc&15];
        crc=(crc>>4)^table[crc&15];
    }
    return crc^0xFFFFFFFFUL;
}
static void box(int x,int y,int w,int h,uint8_t color) {
    if (x>=312 || y>=clip_bottom || x+w<=0 || y+h<=clip_top) return;
    if(x<0){w+=x;x=0;} if(y<clip_top){h-=clip_top-y;y=clip_top;}
    if(x+w>312)w=312-x; if(y+h>clip_bottom)h=clip_bottom-y;
    if(w>0&&h>0)display_rect(x,y,w,h,color);
}
static void text(int x,int y,const char *s,uint8_t color,bool bold) {
    uint8_t (*buffer)[240]=display_pixels();
    int r0=y<clip_top?clip_top-y:0,r1=y+13>clip_bottom?clip_bottom-y:13;
    for(;*s;s++,x+=6) {
        uint8_t c=(uint8_t)*s;
        const uint8_t *glyph;
        int r;
        if(x>=312)break;
        if(x+7<=0)continue;
        if(c<32||c>126)c='?';
        glyph=cozette[c-32];
        for(r=r0;r<r1;r++) {
            uint8_t bits=glyph[r]&0xFC,*dst=(uint8_t*)buffer+(y+r);
            if(bold)bits|=bits>>1;
            if(x>=0&&x+7<=312) {
                dst+=(unsigned int)x*240;
                if(bits&128)dst[0]=color;
                if(bits&64)dst[1*240]=color;
                if(bits&32)dst[2*240]=color;
                if(bits&16)dst[3*240]=color;
                if(bits&8)dst[4*240]=color;
                if(bits&4)dst[5*240]=color;
                if(bits&2)dst[6*240]=color;
            } else {
                uint8_t k;
                for(k=0;k<7;k++)if((bits&(128>>k))&&x+k>=0&&x+k<312)dst[(x+k)*240]=color;
            }
        }
    }
}
static void ui_text(int x,int y,const char*s,uint8_t color,bool bold) {
    int oldt=clip_top,oldb=clip_bottom;
    clip_top=0;clip_bottom=240;text(x,y,s,color,bold);clip_top=oldt;clip_bottom=oldb;
}
static void palette(void) {
    /* Neutral shades only; semantic note indices remain backwards-compatible.
     * PL111 palette bit 15 supplies the extra green bit for light grays. */
    static const uint16_t colors[]={
        gfx_RGBTo1555(0,0,0),
        gfx_RGBTo1555(32,32,32),
        gfx_RGBTo1555(112,112,112),
        gfx_RGBTo1555(208,208,208) | 0x8000,
        gfx_RGBTo1555(255,255,255) | 0x8000,
        gfx_RGBTo1555(240,240,240) | 0x8000,
        gfx_RGBTo1555(48,48,48),
        gfx_RGBTo1555(80,80,80),
        gfx_RGBTo1555(112,112,112),
        gfx_RGBTo1555(0,0,0),
        gfx_RGBTo1555(176,176,176) | 0x8000,
        gfx_RGBTo1555(96,96,96),
    };
    gfx_SetPalette(colors,sizeof(colors),0);
}
static void header(const char *title,const char *subtitle) {
    gfx_FillScreen(PAPER);
    clip_top=0;clip_bottom=240;
    box(0,0,312,29,INK);
    ui_text(10,7,title,PAPER,true);
    if(subtitle)ui_text(235,7,subtitle,RULE,false);
}
static void scan_notes(void) {
    void *vat=NULL;
    char *name;
    count=0;
    while(count<MAX_NOTES&&(name=ti_Detect(&vat,"KNOTE1"))) {
        uint8_t h;
        const uint8_t *p;
        strcpy(notes[count].name,name);
        h=ti_Open(notes[count].name,"r");
        if(!h)continue;
        p=ti_GetDataPtr(h);
        if(ti_GetSize(h)>=META_HEADER&&p[6]==1&&p[7]>0&&p[7]<=MAX_CHUNKS&&
           ti_GetSize(h)==META_HEADER+14*p[7]&&memchr(p+12,0,64)) {
            memcpy(notes[count].title,p+12,64);count++;
        }
        ti_Close(h);
    }
    /* Stable alphabetical library; metadata discovery needs no generated global index. */
    if(count>1) {
        uint8_t i,j;
        for(i=1;i<count;i++)for(j=i;j>0&&strcmp(notes[j].title,notes[j-1].title)<0;j--){
            Note tmp=notes[j];notes[j]=notes[j-1];notes[j-1]=tmp;
        }
    }
}
static void op_bounds(uint8_t kind,const uint8_t *q,uint16_t *top,uint16_t *bottom) {
    unsigned int y=u16(q+2),end;
    if(kind==1)end=y+13;
    else if(kind==2) {
        unsigned int y2=u16(q+6);
        end=(y>y2?y:y2)+1;
        if(y2<y)y=y2;
    } else end=y+u16(q+6);
    *top=y;*bottom=end>65535?65535:end;
}
static void cache_note_ops(void) {
    uint8_t i;
    cached_ops=0;cache_complete=true;
    for(i=0;i<nchunks;i++) {
        unsigned int at=4;
        while(at<chunks[i].size) {
            const uint8_t *p=chunks[i].data+at;
            CachedOp *op;
            if(cached_ops==MAX_CACHED_OPS){cache_complete=false;return;}
            op=&op_cache[cached_ops++];
            op->kind=p[0];op->payload=p+3;
            op_bounds(op->kind,op->payload,&op->top,&op->bottom);
            at+=3+u16(p+1);
        }
    }
}
static bool valid_ops(const uint8_t *p,uint16_t size) {
    unsigned int at=4;
    while(at<size) {
        uint8_t kind;unsigned int len;const uint8_t*q;
        if(size-at<3)return false;
        kind=p[at];len=u16(p+at+1);at+=3;
        if(len>size-at)return false;
        q=p+at;
        if(kind==1) {
            if(len<6||len>126||q[4]>1||q[5]>9)return false;
        } else if(kind==2||kind==3) {
            if(len!=9||q[8]>9)return false;
        } else if(kind==4||kind==5) {
            uint16_t w,h;
            if(len<8)return false;
            w=u16(q+4);h=u16(q+6);
            if(w==0||w>2048||h==0||h>180||((unsigned int)(w+(kind==5?3:7))/(kind==5?4:8))*h!=len-8)return false;
        } else return false;
        /* Keep arithmetic inside safe signed 24-bit coordinates. */
        if(u16(q)>65000||u16(q+2)>65000)return false;
        at+=len;
    }
    return at==size;
}
static bool load_note(uint8_t which) {
    uint8_t mh=ti_Open(notes[which].name,"r"),i;
    const uint8_t *p;
    if(!mh){strcpy(error_text,"Metadata missing");return false;}
    p=ti_GetDataPtr(mh);
    nchunks=p[7];doc_height=u16(p+8);doc_width=u16(p+10);
    if(!doc_height||doc_height>65000||doc_width>65000){ti_Close(mh);strcpy(error_text,"Invalid document bounds");return false;}
    for(i=0;i<nchunks;i++) {
        const uint8_t *entry=p+META_HEADER+14*i;
        char name[9];uint8_t h;
        memcpy(name,entry,8);name[8]=0;
        h=ti_Open(name,"r");
        if(!h){snprintf(error_text,sizeof(error_text),"Missing chunk %s",name);ti_Close(mh);return false;}
        chunks[i].data=ti_GetDataPtr(h);chunks[i].size=ti_GetSize(h);
        if(chunks[i].size!=u16(entry+8)||chunks[i].size<4||
           memcmp(chunks[i].data,"KNC1",4)||
           crc32(chunks[i].data,chunks[i].size)!=u32(entry+10)||
           !valid_ops(chunks[i].data,chunks[i].size)) {
            ti_Close(h);ti_Close(mh);strcpy(error_text,"Damaged/unsupported note chunk");return false;
        }
        ti_Close(h);
    }
    ti_Close(mh);
    sx=sy=0;frame_valid=false;cache_note_ops();return true;
}
static void draw_op(uint8_t kind,const uint8_t *q,unsigned int len) {
    int x=(int)u16(q)-sx,y=(int)u16(q+2)-sy+TOP;
    if(kind==1) {
        char str[121];memcpy(str,q+6,len-6);str[len-6]=0;
        /* Keywords keep a distinct weight as well as a neutral shade. */
        text(x,y,str,q[5],q[4]||q[5]==PURPLE);
    } else if(kind==2) {
        display_line(x,y,(int)u16(q+4)-sx,(int)u16(q+6)-sy+TOP,clip_top,clip_bottom,q[8]);
    } else if(kind==3)box(x,y,u16(q+4),u16(q+6),q[8]);
    else {
        int w=u16(q+4),h=u16(q+6),r,c,stride=(w+(kind==5?3:7))/(kind==5?4:8);
        int r0=y<clip_top?clip_top-y:0,r1=y+h>clip_bottom?clip_bottom-y:h;
        int c0=x<0?-x:0,c1=x+w>312?312-x:w;
        for(r=r0;r<r1;r++) {
            uint8_t *dst=(uint8_t*)display_pixels()+(y+r);
            const uint8_t *row=q+8+r*stride;
            for(c=c0;c<c1;c++) {
                uint8_t shade=kind==5?(row[c/4]>>(6-2*(c%4)))&3:
                    ((row[c/8]>>(7-c%8))&1)*3;
                if(shade)dst[(x+c)*240]=shade==3?INK:shade==2?11:10;
            }
        }
    }
}
static void render_ops(void) {
    int top=sy+clip_top-TOP,bottom=sy+clip_bottom-TOP;
    unsigned int i;
    if(cache_complete) {
        for(i=0;i<cached_ops;i++) {
            CachedOp *op=&op_cache[i];
            if(op->top<bottom&&op->bottom>top)
                draw_op(op->kind,op->payload,u16(op->payload-2));
        }
    } else {
        for(i=0;i<nchunks;i++) {
            unsigned int at=4;
            while(at<chunks[i].size) {
                const uint8_t *p=chunks[i].data+at;
                uint16_t y0,y1,len=u16(p+1);
                op_bounds(p[0],p+3,&y0,&y1);
                if(y0<bottom&&y1>top)draw_op(p[0],p+3,len);
                at+=3+len;
            }
        }
    }
}
static void render_note(uint8_t which) {
    char buf[24],title[37];
    int dy=sy-previous_sy;
    bool incremental=frame_valid&&sx==previous_sx&&dy&&dy>-VIEW_H&&dy<VIEW_H;
    /* Custom glyph/bitmap writes must wait before touching the old LCD buffer. */
    gfx_Wait();
    if(incremental) {
        const uint8_t *buffer=(const uint8_t*)display_pixels();
        const uint8_t *screen=buffer==gfx_vram?gfx_vram+76800:gfx_vram;
        display_shift(screen,TOP,BOTTOM,dy);
        if(dy>0){clip_top=BOTTOM-dy;clip_bottom=BOTTOM;}
        else {clip_top=TOP;clip_bottom=TOP-dy;}
        box(0,clip_top,312,clip_bottom-clip_top,PAPER);
    } else {
        strncpy(title,notes[which].title,36);title[36]=0;
        header(title,NULL);
        clip_top=TOP;clip_bottom=BOTTOM;
    }
    render_ops();
    clip_top=0;clip_bottom=240;
    if(!incremental) {
        box(0,220,312,20,CODEBG);
        ui_text(8,223,"CLEAR back +/- page <> pan",MUTED,false);
    } else box(232,220,80,20,CODEBG);
    snprintf(buf,sizeof(buf),"%u/%u",(unsigned int)sy,(unsigned int)doc_height);
    ui_text(234,223,buf,ACCENT,false);
    display_rect(312,TOP,8,VIEW_H,PAPER);
    display_rect(316,TOP,2,VIEW_H,RULE);
    display_rect(315,TOP+(unsigned long)sy*(VIEW_H-12)/(doc_height>VIEW_H?doc_height-VIEW_H:1),4,12,ACCENT);
    display_present();
    /* Establish matching chrome in both buffers after a jump, pan or new note. */
    if(!incremental)gfx_BlitScreen();
    previous_sx=sx;previous_sy=sy;frame_valid=true;
}
static void menu(uint8_t selected) {
    uint8_t i,start=selected/5*5;char number[18];
    header("CE NOTES","LIBRARY");
    if(!count) {
        ui_text(12,80,"No notes found.",INK,true);
        ui_text(12,105,"Convert Markdown on your computer.",MUTED,false);
        ui_text(12,123,"Transfer all generated .8xv files.",MUTED,false);
    }
    for(i=start;i<count&&i<start+5;i++) {
        int y=64+(i-start)*29;char title[45];
        if(i==selected)box(8,y-3,302,27,CODEBG);
        if(i==selected)box(8,y-3,3,27,ACCENT);
        strncpy(title,notes[i].title,44);title[44]=0;
        ui_text(18,y,title,i==selected?ACCENT:INK,i==selected);
        snprintf(number,sizeof(number),"%02u",(unsigned int)i+1);
        ui_text(284,y,number,MUTED,false);
    }
    box(0,220,312,20,CODEBG);
    ui_text(10,223,"ENTER read  2ND code  CLEAR quit",MUTED,false);
    snprintf(number,sizeof(number),"%u notes",(unsigned int)count);
    ui_text(258,223,number,ACCENT,false);
    display_present();
}

#ifdef __ez80__
static int scan_digit_key(void) {
    if(kb_Data[3]&kb_0)return '0';
    if(kb_Data[3]&kb_1)return '1';
    if(kb_Data[4]&kb_2)return '2';
    if(kb_Data[5]&kb_3)return '3';
    if(kb_Data[3]&kb_4)return '4';
    if(kb_Data[4]&kb_5)return '5';
    if(kb_Data[5]&kb_6)return '6';
    if(kb_Data[3]&kb_7)return '7';
    if(kb_Data[4]&kb_8)return '8';
    if(kb_Data[5]&kb_9)return '9';
    return -1;
}

static void draw_code_screen(const char *code,unsigned len,const char *msg1,const char *msg2,int pct) {
    char slots[18];unsigned i,si=0;
    header("CE NOTES","UPLINK");
    ui_text(14,50,"Enter 8-digit note code:",MUTED,false);
    box(14,72,184,32,CODEBG);
    box(14,72,3,32,ACCENT);
    for(i=0;i<8;i++) {
        if(i==4){slots[si++]=' ';slots[si++]=' ';}
        slots[si++]=i<len?code[i]:'_';
        if(i<7&&i!=3)slots[si++]=' ';
    }
    slots[si]=0;
    ui_text(28,82,slots,INK,true);
    if(pct>=0) {
        int fill=(280*pct)/100;
        box(14,122,284,12,RULE);
        box(16,124,280,8,PAPER);
        if(fill>0)box(16,124,fill,8,ACCENT);
    }
    if(msg1&&msg1[0])ui_text(14,144,msg1,INK,false);
    if(msg2&&msg2[0])ui_text(14,162,msg2,MUTED,false);
    box(0,220,312,20,CODEBG);
    ui_text(10,223,"0-9 digits  DEL back  ENTER get  CLEAR back",MUTED,false);
    display_present();
    gfx_BlitScreen();
}

static void code_progress_cb(uint8_t pct,void *user) {
    draw_code_screen((const char*)user,8,"Downloading note from Uplink...","CLEAR cancels",(int)pct);
}

static bool redeem_note_screen(uint8_t *selected_out) {
    char code[9]={0},msg1[52]="",msg2[52]="";
    unsigned len=0;
    if(!uplink_is_loaded()) {
        strcpy(msg1,"Missing UPLNKLIB.8xv library.");
        strcpy(msg2,"Open CE Notes from UPLINK Wi-Fi.");
        while(kb_AnyKey())kb_Scan();
        draw_code_screen(code,0,msg1,msg2,-1);
        for(;;){kb_Scan();if(kb_Data[6]&kb_Clear){while(kb_AnyKey())kb_Scan();return false;}}
    }
    {
        uint8_t sh=ti_Open("ULSTATE","r");
        if(sh){strcpy(msg2,"Uplink Wi-Fi link ready");ti_Close(sh);}
    }
    while(kb_AnyKey())kb_Scan();
    draw_code_screen(code,len,msg1,msg2,-1);
    for(;;) {
        int d;
        kb_Scan();
        if(kb_Data[6]&kb_Clear){while(kb_AnyKey())kb_Scan();return false;}
        if((kb_Data[1]&kb_Del)&&len>0) {
            code[--len]=0;msg1[0]=0;
            draw_code_screen(code,len,msg1,msg2,-1);
            while(kb_AnyKey())kb_Scan();
            continue;
        }
        d=scan_digit_key();
        if(d>=0&&len<8) {
            code[len++]=(char)d;code[len]=0;msg1[0]=0;
            draw_code_screen(code,len,msg1,msg2,-1);
            while(kb_AnyKey())kb_Scan();
            continue;
        }
        if(kb_Data[6]&kb_Enter) {
            static uplink_ctx_t ul;
            static char vars[34][9];
            unsigned var_count=0,i,j;
            char title[21]={0};
            int rc;
            while(kb_AnyKey())kb_Scan();
            if(!uplink_valid_drop_code(code)) {
                strcpy(msg1,"Enter all 8 numeric digits (0-9).");
                draw_code_screen(code,len,msg1,msg2,-1);
                continue;
            }
            draw_code_screen(code,len,"Connecting to Uplink...","",0);
            rc=uplink_open(&ul);
            if(rc!=UPLINK_OK) {
                strncpy(msg1,uplink_last_error(&ul),sizeof(msg1)-1);msg1[sizeof(msg1)-1]=0;
                strcpy(msg2,"Connect Wi-Fi in UPLINK first.");
                draw_code_screen(code,len,msg1,msg2,-1);
                continue;
            }
            rc=uplink_redeem_code(&ul,code,vars,34,&var_count,title,code_progress_cb,code);
            uplink_close(&ul);
            if(rc==UPLINK_OK) {
                scan_notes();
                for(i=0;i<var_count;i++) {
                    if(vars[i][0]=='N') {
                        for(j=0;j<count;j++) {
                            if(!strcmp(notes[j].name,vars[i])){*selected_out=(uint8_t)j;return true;}
                        }
                    }
                }
                return true;
            }
            if(rc==UPLINK_ERR_HTTP&&ul.last_http==404)strcpy(msg1,"Code not found or expired.");
            else if(rc==UPLINK_ERR_HTTP&&ul.last_http==429)strcpy(msg1,"Too many attempts. Wait 5 min.");
            else {strncpy(msg1,uplink_last_error(&ul),sizeof(msg1)-1);msg1[sizeof(msg1)-1]=0;}
            snprintf(msg2,sizeof(msg2),"Redeem failed (%d)",rc);
            draw_code_screen(code,len,msg1,msg2,-1);
        }
    }
}
#endif
int main(void) {
    uint8_t selected=0;
    bool viewing=false,dirty=true;
    ScrollRepeat arrows={0},pages={0};
    gfx_Begin();display_begin();palette();gfx_SetDrawBuffer();
    scan_notes();
    /* Do not treat the shell's launch key as an app command. */
    do { kb_Scan(); } while(kb_AnyKey());
#ifdef __ez80__
    if(uplink_is_loaded()) {
        char launch_verb[16]={0};
        if(uplink_take_launch_action("CENOTES",launch_verb)&&!strcmp(launch_verb,"redeem")) {
            if(redeem_note_screen(&selected)&&count&&load_note(selected)) {
                viewing=true;
            } else {
                display_end();gfx_End();return 0;
            }
        }
    }
#endif
    while(true) {
        int maxy=doc_height>VIEW_H?doc_height-VIEW_H:0,maxx=doc_width>312?doc_width-312:0;
        if(dirty){if(viewing)render_note(selected);else menu(selected);dirty=false;}
        kb_Scan();
        if(kb_Data[6]&kb_Clear) {
            while(kb_AnyKey())kb_Scan();
            if(viewing){viewing=false;dirty=true;continue;}break;
        }
        if(viewing) {
            int oldx=sx,oldy=sy;
            uint8_t keys=kb_Data[7]&(kb_Down|kb_Up|kb_Right|kb_Left);
            uint8_t pagekeys=kb_Data[6]&(kb_Add|kb_Sub);
            uint32_t now=clock();
            int step=scroll_repeat(&arrows,keys,now,false);
            int page=scroll_repeat(&pages,pagekeys,now,true);
            if(kb_Data[7]&kb_Down)sy+=step;
            if(kb_Data[7]&kb_Up)sy-=step;
            if(kb_Data[7]&kb_Right)sx+=step;
            if(kb_Data[7]&kb_Left)sx-=step;
            if(page&&(kb_Data[6]&kb_Add))sy+=VIEW_H-16;
            if(page&&(kb_Data[6]&kb_Sub))sy-=VIEW_H-16;
            if(kb_Data[1]&kb_2nd)sy=0;
            if(kb_Data[1]&kb_Mode)sy=maxy;
            if(sy<0)sy=0;if(sy>maxy)sy=maxy;
            if(sx<0)sx=0;if(sx>maxx)sx=maxx;
            dirty=oldx!=sx||oldy!=sy;

        } else {
            if(count&&(kb_Data[7]&kb_Down)){selected=(selected+1)%count;dirty=true;delay(140);}
            if(count&&(kb_Data[7]&kb_Up)){selected=selected?selected-1:count-1;dirty=true;delay(140);}
#ifdef __ez80__
            if(kb_Data[1]&kb_2nd) {
                if(redeem_note_screen(&selected)&&count&&load_note(selected)) {
                    viewing=true;arrows.keys=pages.keys=0;
                }
                dirty=true;
                continue;
            }
#endif
            if(count&&(kb_Data[6]&kb_Enter)) {
                header("OPENING NOTE",NULL);display_present();
                if(load_note(selected)){viewing=true;dirty=true;arrows.keys=pages.keys=0;}
                else {
                    header("CANNOT OPEN",NULL);
                    ui_text(12,70,error_text,RED,false);
                    ui_text(12,115,"Check every note file was sent.",MUTED,false);
                    ui_text(12,145,"Press any key to return.",MUTED,false);display_present();
                    while(kb_AnyKey())kb_Scan();
                    do{kb_Scan();}while(!kb_AnyKey());
                    dirty=true;
                }
                while(kb_AnyKey())kb_Scan();
            }
        }
    }
    display_end();gfx_End();return 0;
}
