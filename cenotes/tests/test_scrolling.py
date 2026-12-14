"""Native sanitizer regressions for the actual renderer helpers and key repeat."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless(shutil.which("cc"), "C host compiler unavailable")
class ScrollingTests(unittest.TestCase):
    def run_c(self, code):
        with tempfile.TemporaryDirectory() as td:
            source, exe = Path(td) / "test.c", Path(td) / "test"
            source.write_text(code)
            subprocess.run(
                ["cc", "-std=c99", "-g", "-O1", "-fsanitize=address,undefined",
                 "-I", str(ROOT / "src"), str(source), "-o", str(exe)],
                check=True, capture_output=True,
            )
            subprocess.run([str(exe)], check=True)

    def test_repeat_acceleration_release_and_clock_wrap(self):
        self.run_c(r'''
#include <assert.h>
#include "scroll.h"
int main(void) {
    ScrollRepeat r={0};
    assert(scroll_repeat(&r,1,0,false)==4);
    assert(scroll_repeat(&r,1,654,false)==0);
    assert(scroll_repeat(&r,1,655,false)==4);
    assert(scroll_repeat(&r,1,13107,false)==6);
    assert(scroll_repeat(&r,1,32768,false)==10);
    assert(scroll_repeat(&r,2,32769,false)==4);
    assert(scroll_repeat(&r,0,32770,false)==0);
    assert(scroll_repeat(&r,2,32771,false)==4);
    r.keys=0;
    assert(scroll_repeat(&r,1,UINT32_MAX-100,false)==4);
    assert(scroll_repeat(&r,1,10,false)==0);
    assert(scroll_repeat(&r,1,554,false)==4);
    r.keys=0;
    assert(scroll_repeat(&r,1,0,true)==1);
    assert(scroll_repeat(&r,1,5897,true)==0);
    assert(scroll_repeat(&r,1,5898,true)==1);
    return 0;
}
''')

    def test_glyph_pixels_match_original_with_clipping(self):
        src = (ROOT / "src/main.c").read_text()
        text = src[src.index("static void text("):src.index("static void ui_text(")]
        self.run_c(r'''
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include "cozette.h"
static uint8_t actual[320][240], expected[320][240];
#define gfx_vbuffer actual
#define CENOTES_HOST_TEST
#include "display.h"
static int clip_top,clip_bottom;
''' + text + r'''
static void original(int x,int y,const char*s,uint8_t color,bool bold) {
    for(;*s;s++,x+=6) {
        uint8_t c=(uint8_t)*s,r,k;
        if(x>=312)break;
        if(x+6<0)continue;
        if(c<32||c>126)c='?';
        for(r=0;r<13;r++) {
            int yy=y+r;
            uint8_t row=cozette[c-32][r];
            if(yy<clip_top||yy>=clip_bottom)continue;
            for(k=0;k<6;k++)if(row&(128>>k)) {
                int xx=x+k;
                if(xx>=0&&xx<312)expected[xx][yy]=color;
                if(bold&&xx+1>=0&&xx+1<312)expected[xx+1][yy]=color;
            }
        }
    }
}
int main(void) {
    char chars[97];
    unsigned int i,b,band;
    int x,y;
    for(i=0;i<95;i++)chars[i]=(char)(i+32);
    chars[95]=1;chars[96]=0;
    for(b=0;b<2;b++)for(band=0;band<3;band++) {
        clip_top=band==0?0:band==1?32:214;
        clip_bottom=band==0?240:band==1?36:218;
        for(x=-14;x<320;x+=7)for(y=clip_top-15;y<=clip_bottom+3;y+=3) {
            memset(actual,4,sizeof(actual));memset(expected,4,sizeof(expected));
            text(x,y,chars,9,b);original(x,y,chars,9,b);
            if(memcmp(actual,expected,sizeof(actual))) { for(int yy=0;yy<240;yy++)for(int xx=0;xx<320;xx++)if(actual[xx][yy]!=expected[xx][yy]){fprintf(stderr,"x=%d y=%d bold=%u clip=%d..%d pixel=%d,%d got=%u want=%u\\n",x,y,b,clip_top,clip_bottom,xx,yy,actual[xx][yy],expected[xx][yy]);return 1;} }
        }
    }
    return 0;
}
''')

    def test_cached_and_streaming_ops_preserve_order_and_bounds(self):
        src = (ROOT / "src/main.c").read_text()
        helpers = src[src.index("static void op_bounds("):src.index("static bool valid_ops(")]
        render = src[src.index("static void render_ops("):src.index("static void render_note(")]
        self.run_c(r'''
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include <stdlib.h>
#define TOP 32
#define MAX_CACHED_OPS 2048
typedef struct {const uint8_t *data;uint16_t size;} Chunk;
typedef struct {const uint8_t *payload;uint16_t top,bottom;uint8_t kind;} CachedOp;
static Chunk chunks[2];
static uint8_t nchunks=2;
static CachedOp op_cache[MAX_CACHED_OPS];
static unsigned int cached_ops;
static bool cache_complete;
static int sy,clip_top,clip_bottom;
static unsigned int visited[4000],nvisited;
static uint16_t u16(const uint8_t*p){return p[0]|(uint16_t)p[1]<<8;}
static void draw_op(uint8_t kind,const uint8_t*q,unsigned int len) {
    assert(kind==1&&len==7);
    visited[nvisited++]=u16(q);
}
''' + helpers + render + r'''
static void put16(uint8_t*p,unsigned int n){p[0]=n;p[1]=n>>8;}
int main(void) {
    unsigned int count,i,b,expected[4000],want;
    uint16_t top,bottom;
    uint8_t line[9]={0},rect[9]={0};
    put16(line+2,200);put16(line+6,100);
    op_bounds(2,line,&top,&bottom);assert(top==100&&bottom==201);
    put16(rect+2,65000);put16(rect+6,65000);
    op_bounds(3,rect,&top,&bottom);assert(top==65000&&bottom==65535);
    for(count=500;count<=1500;count+=1000) {
        for(b=0;b<2;b++) {
            uint8_t *data=calloc(1,4+count*10);
            chunks[b].data=data;chunks[b].size=4+count*10;
            for(i=0;i<count;i++) {
                uint8_t *p=data+4+i*10;
                p[0]=1;put16(p+1,7);put16(p+3,b*count+i);
                put16(p+5,((i*37+b*13)%2000));
            }
        }
        cache_note_ops();
        assert(cache_complete==(count==500));
        for(sy=0;sy<2100;sy+=23) {
            clip_top=32;clip_bottom=sy%2?36:218;
            want=0;
            for(b=0;b<2;b++)for(i=0;i<count;i++) {
                unsigned int y=((i*37+b*13)%2000);
                if(y<(unsigned)(sy+clip_bottom-TOP)&&y+13>(unsigned)sy)
                    expected[want++]=b*count+i;
            }
            nvisited=0;render_ops();
            assert(nvisited==want);
            assert(!memcmp(visited,expected,want*sizeof(unsigned int)));
        }
        for(b=0;b<2;b++)free((void*)chunks[b].data);
    }
    return 0;
}
''')

    def test_column_rect_shift_and_clipped_lines(self):
        self.run_c(r'''
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
static uint8_t actual[320][240],front[320][240];
#define gfx_vbuffer actual
#define CENOTES_HOST_TEST
#include "display.h"
int main(void) {
    int x,y,dy;
    memset(actual,4,sizeof(actual));
    display_rect(3,7,9,11,8);
    for(x=0;x<320;x++)for(y=0;y<240;y++)
        assert(actual[x][y]==((x>=3&&x<12&&y>=7&&y<18)?8:4));
    for(x=0;x<320;x++)for(y=0;y<240;y++)front[x][y]=(x*7+y*13)%251;
    for(dy=-185;dy<=185;dy++)if(dy) {
        memset(actual,255,sizeof(actual));
        display_shift((const uint8_t*)front,32,218,dy);
        for(x=0;x<320;x++)for(y=0;y<240;y++) {
            bool copied=x<312&&y>=32&&y<218&&y+dy>=32&&y+dy<218;
            assert(actual[x][y]==(copied?front[x][y+dy]:255));
        }
    }
    memset(actual,0,sizeof(actual));
    display_line(-65535,100,65535,100,32,218,9);
    for(x=0;x<320;x++)for(y=0;y<240;y++)
        assert(actual[x][y]==((x<312&&y==100)?9:0));
    memset(actual,0,sizeof(actual));
    display_line(100,-65535,100,65535,32,218,9);
    for(x=0;x<320;x++)for(y=0;y<240;y++)
        assert(actual[x][y]==((x==100&&y>=32&&y<218)?9:0));
    display_line(-65535,-65535,-1,-1,32,218,9);
    display_line(100,100,100,100,32,218,9);
    return 0;
}
''')

    def test_display_waits_and_restores_lcd_mode(self):
        src=(ROOT / "src/display.h").read_text()
        begin=src[src.index("static void display_begin"):src.index("static void display_end")]
        end=src[src.index("static void display_end"):src.index("static void display_present")]
        present=src[src.index("static void display_present"):src.index("#endif")]
        self.assertIn("LCD_MADCTL_DEFAULT ^ LCD_MV",begin)
        self.assertIn("lcd_SetColumnAddress(0,239)",begin)
        self.assertIn("lcd_SetRowAddress(0,319)",begin)
        self.assertIn("lcd_SetRamAccessOrder(LCD_MADCTL_DEFAULT)",end)
        self.assertIn("lcd_SetColumnAddress(0,319)",end)
        self.assertIn("lcd_SetRowAddress(0,239)",end)
        self.assertLess(present.index("gfx_SwapDraw()"),present.index("gfx_Wait()"))


    def test_palette_is_neutral_and_keywords_have_weight(self):
        import re
        src=(ROOT / "src/main.c").read_text()
        palette=src[src.index("static void palette("):src.index("static void header(")]
        colors=[tuple(map(int,c)) for c in re.findall(r"gfx_RGBTo1555\((\d+),(\d+),(\d+)\)",palette)]
        self.assertEqual(len(colors),12)
        self.assertTrue(all(r==g==b for r,g,b in colors))
        self.assertEqual(colors[0],(0,0,0))
        self.assertEqual(colors[4],(255,255,255))
        self.assertEqual(len(set(colors[i] for i in (6,7,8,9))),4)
        self.assertIn("q[4]||q[5]==PURPLE",src)

    def test_horizontal_pan_uses_same_small_accelerated_steps(self):
        src=(ROOT / "src/main.c").read_text()
        self.assertIn("sx+=step;",src)
        self.assertIn("sx-=step;",src)
        self.assertNotIn("sx+=step*2",src)
        self.assertNotIn("sx-=step*2",src)

    def test_light_palette_gray_has_extra_green_bit(self):
        src=(ROOT / "src/main.c").read_text()
        for value in (208,255,240,176):
            self.assertIn(f"gfx_RGBTo1555({value},{value},{value}) | 0x8000",src)
