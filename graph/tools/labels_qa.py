#!/usr/bin/env python3
from emulator import Emulator,ROOT
e=Emulator(ROOT/'screenshots/labels')
def labels():e.key('mode');e.key('up');e.key('enter')
try:
 e.launch(ROOT/'bin/GRAPH.8xp');e.key('enter',wait=10000);e.shot('01-default-no-axis-names')
 labels();e.key('enter');e.key('alpha');e.key('4');e.key('enter');e.shot('02-x-name')
 labels();e.key('down');e.key('enter');e.key('alpha');e.key('6');e.key('enter');e.shot('03-both-names')
 labels();e.key('down');e.key('down');e.key('enter')
 for k in ['alpha','math','alpha','8','alpha','sin','xtn']:e.key(k)
 e.shot('04-note-editor');e.key('enter')
 e.key('clear');e.key('2');e.key('enter');e.key('clear');e.key('1');e.key('enter');e.shot('05-pinned-apex')
 e.key('stat');e.shot('06-legend-hidden');e.key('right',hold=1800);e.key('up',hold=1500);e.shot('07-labels-follow-world')
 e.key('window')
 for ks in [('1','0','0'),('1','2','0'),('2','0'),('3','2')]:
  e.key('clear')
  for k in ks:e.key(k)
  e.key('enter')
 e.cmd('run 10000');e.shot('08-axes-offscreen-ticks')
finally:e.close()
