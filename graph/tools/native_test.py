#!/usr/bin/env python3
"""Compile the same host tests for eZ80 and run them in private local CEmu."""
import os,shutil,subprocess,re
from emulator import Emulator,ROOT
out=ROOT/'dist/native-test';(out/'src').mkdir(parents=True,exist_ok=True)
for f in ['expr.c','expr.h','solve.c','solve.h','format.c']:shutil.copy(ROOT/'src'/f,out/'src'/f)
test=(ROOT/'tests/test_core.c').read_text().replace('../src/','')
test=re.sub(r'#define CHECK\(x\).*',r'#define CHECK(condition) do { checks++;if(!(condition)){failure=__LINE__;failure_count=r.count;memcpy(failure_roots,r.x,sizeof(failure_roots));return 1;} }while(0)',test)
test=test.replace('static int checks;','static int checks,failure,failure_count;static float failure_roots[4];').replace('int main(void)','int core_test_main(void)')
test=test.replace('printf("%d checks passed\\n",checks);','')
(out/'src/cases.inc').write_text(test)
(out/'makefile').write_text('NAME = TEST\nCOMPRESSED = NO\nARCHIVED = YES\nCFLAGS = -Wall -Oz\ninclude $(shell cedev-config --makefile)\n')
(out/'src/main.c').write_text(r'''
#include "cases.inc"
#include <keypadc.h>
#include <graphx.h>
int main(void){
 int status=core_test_main();char s[90];
 gfx_Begin();gfx_FillScreen(255);gfx_SetTextFGColor(0);
 gfx_PrintStringXY(status?"NATIVE CORE TESTS FAILED":"NATIVE CORE TESTS PASSED",8,30);
 sprintf(s,"%d checks, first failure line %d",checks,failure);gfx_PrintStringXY(s,8,60);
 { int i;void format(char*,float);char a[25];sprintf(s,"Root count %d",failure_count);gfx_PrintStringXY(s,8,85);for(i=0;i<4;i++){format(a,failure_roots[i]);gfx_PrintStringXY(a,8,110+i*20);} }while(1)kb_Scan();
}
''')
env=dict(os.environ)
subprocess.run(['make','-j2'],cwd=out,env=env,check=True,stdout=(out/'build.log').open('w'),stderr=subprocess.STDOUT)
e=Emulator(out)
try:
 e.launch(out/'bin/TEST.8xp');e.key('enter',wait=120000);e.shot('native')
finally:e.close()
print(out/'native.png')
