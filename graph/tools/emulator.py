#!/usr/bin/env python3
"""Private local CEmu harness. Never connects real USB or distributes ROMs."""
import os,subprocess
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
EMU=Path(os.environ.get('CEMU_HEADLESS',ROOT.parent/'cenotes/.emulator/tests/autotester/cemu-headless'))
STATE=Path(os.environ.get('CEMU_STATE',ROOT.parent/'cenotes/.emulator/home.ce'))
class Emulator:
    def __init__(self,out):
        self.out=Path(out);self.out.mkdir(parents=True,exist_ok=True)
        self.log=(self.out/'emulator.log').open('w')
        self.p=subprocess.Popen([str(EMU),'--image',str(STATE)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=self.log,text=True,bufsize=1)
        self.response();self.cmd('panel-accurate')
    def response(self):
        while True:
            s=self.p.stdout.readline()
            if not s:raise RuntimeError('CEmu stopped')
            self.log.write(s);self.log.flush()
            if s.startswith(('OK','ERR','CEMU_HEADLESS_READY')):return s
    def cmd(self,s):
        self.p.stdin.write(s+'\n');self.p.stdin.flush();r=self.response()
        if r.startswith('ERR'):raise RuntimeError(r)
        return r
    def key(self,k,hold=60,wait=700):
        self.cmd('key '+k+' '+str(hold));self.cmd('run '+str(wait))
    def shot(self,name):
        f=(self.out/(name+'.bmp')).resolve();self.cmd('screenshot '+str(f))
        with Image.open(f) as im:im.save(f.with_suffix('.png'))
        f.unlink()
    def launch(self,program):
        for f in (ROOT/'assets/clibs').glob('*.8xv'):self.cmd('send-file archive '+str(f))
        self.cmd('send-file archive '+str(Path(program).resolve()))
        for k in ['clear','prgm','1','enter']:self.key(k)
        if Path(program).stem.upper()>'DDLC':self.key('down')
    def close(self):
        try:self.cmd('quit')
        finally:self.p.terminate();self.p.wait(timeout=10);self.log.close()
if __name__=='__main__':
    import sys
    e=Emulator(ROOT/'screenshots/initial')
    try:
        e.launch(ROOT/'bin/GRAPH.8xp');e.shot('shell')
        e.key('enter',wait=8000);e.shot('graph')
    finally:e.close()
