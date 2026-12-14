#!/usr/bin/env python3
"""Native eZ80 performance plus pixel reuse comparisons. No physical USB."""
import os,shutil,subprocess,json
from PIL import Image,ImageChops
from emulator import Emulator,ROOT
out=ROOT/'dist/benchmark';(out/'src').mkdir(parents=True,exist_ok=True)
for f in (ROOT/'src').iterdir():
 if f.name not in ['solverui.c','graph.c']:shutil.copy(f,out/'src'/f.name)
shutil.copy(ROOT/'src/graph.c',out/'src/graph.inc')
(out/'makefile').write_text('NAME = BENCH\nCOMPRESSED = NO\nARCHIVED = YES\nBSSHEAP_LOW = 0xD09466\nCFLAGS = -Wall -Oz\ninclude $(shell cedev-config --makefile)\n')
(out/'src/main.c').write_text(r'''
#define main graph_original_main
#include "graph.inc"
#undef main
static void pause_test(void){release_keys();while(key()!=kb_KeyEnter);release_keys();}
int main(void){
 int i;clock_t begin,fast,slow,vertical;char label[70];
 for(i=0;i<3;i++)if(enabled[i])expr_compile(&funcs[i],equations[i]);
 ui_begin();rebuild(false);
 for(i=0;i<8;i++){
  int dx=i==0?3:i==1?-6:i==2?12:i==3?-12:0;
  int dy=i==4?3:i==5?-6:i==6?12:i==7?-12:0;
  pan(dx,dy);pause_test();
  project();graph_draw();pause_test();
 }
 cx=cy=0;rebuild(false);
 begin=clock();for(i=0;i<40;i++)pan(3,0);fast=clock()-begin;
 cx=cy=0;rebuild(false);
 begin=clock();for(i=0;i<40;i++){cx+=3*spanx/319;calculate(0,WIDTH);graph_draw();}slow=clock()-begin;
 cx=cy=0;rebuild(false);
 begin=clock();for(i=0;i<40;i++)pan(0,3);vertical=clock()-begin;
 chrome("FRAME BENCHMARK","eZ80","40 frames, 2 functions: sin(x), 0.1x^2-2");
 sprintf(label,"Cached X pan %lu ticks",(unsigned long)fast);text(10,55,label,INK);
 sprintf(label,"Full redraw  %lu ticks",(unsigned long)slow);text(10,85,label,INK);
 sprintf(label,"Cached Y pan %lu ticks",(unsigned long)vertical);text(10,115,label,INK);
 sprintf(label,"CLOCKS_PER_SEC %lu",(unsigned long)CLOCKS_PER_SEC);text(10,155,label,MID);
 present();while(1)kb_Scan();
}
''')
env=dict(os.environ)
subprocess.run(['make','-j2'],cwd=out,env=env,check=True,stdout=(out/'build.log').open('w'),stderr=subprocess.STDOUT)
e=Emulator(out);results=[]
try:
 e.launch(out/'bin/BENCH.8xp');e.key('enter',wait=10000)
 for i in range(8):
  e.shot(f'{i}-cached');e.key('enter',wait=3000);e.shot(f'{i}-full')
  a=Image.open(out/f'{i}-cached.png');b=Image.open(out/f'{i}-full.png')
  diff=ImageChops.difference(a,b);n=sum(any(c) for c in diff.getdata());results.append(dict(case=i,pixels=n,bbox=diff.getbbox()))
  e.key('enter',wait=3000)
 e.cmd('run 180000');e.shot('timings')
finally:e.close()
(out/'pixel-comparisons.json').write_text(json.dumps(results,indent=2))
print(json.dumps(results,indent=2));print(out/'timings.png')
