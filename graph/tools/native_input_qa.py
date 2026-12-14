#!/usr/bin/env python3
"""Private CEmu key/menu flow for safe Classic TI-token input."""
from emulator import Emulator,ROOT

def graph():
 e=Emulator(ROOT/'dist/native-qa/final-graph')
 try:
  e.launch(ROOT/'bin/GRAPH.8xp');e.key('enter',wait=10000);e.shot('01-initial')
  e.key('y=');e.key('enter');e.shot('02-editor')
  e.key('clear')
  for k in ['xtn','pow','2','add','3','xtn']:e.key(k)
  e.shot('03-quadratic');e.key('enter');e.shot('04-saved-list');e.key('clear',wait=10000);e.shot('05-graph')
  e.key('y=');e.key('enter');e.shot('06-prefill')
  e.key('left');e.key('del');e.shot('07-delete')
  e.key('2nd');e.key('mode');e.shot('08-cancel-list')
  e.key('enter');e.key('clear');e.key('2nd');e.key('math');e.shot('09-test-menu');e.key('clear')
  e.key('math');e.shot('10-math-menu');e.key('clear');e.shot('11-menu-return')
  for k in ['sin','xtn','rpar']:e.key(k)
  e.key('enter');e.key('clear',wait=10000);e.shot('12-sin');e.key('clear');e.shot('13-exit')
  # Relaunch from the home command (ENTER repeats prgmGRAPH).
  e.key('down');e.key('enter',wait=10000);e.shot('14-y-persist');e.key('clear')
 finally:e.close()

def solve():
 e=Emulator(ROOT/'dist/native-qa/final-solve')
 try:
  e.launch(ROOT/'bin/SOLVE.8xp');e.key('enter',wait=8000);e.shot('01-main')
  e.key('y=');e.shot('02-prefill');e.key('clear')
  for k in ['sin','xtn','rpar','2nd','math','1','0']:e.key(k)
  e.shot('03-sin-equals');e.key('enter');e.shot('04-accepted');e.key('enter',wait=120000);e.shot('05-sin-roots')
  e.key('clear');e.key('y=');e.key('clear')
  for k in ['xtn','pow','3','sub','xtn','2nd','math','1','0']:e.key(k)
  e.key('enter');e.key('enter',wait=20000);e.shot('06-cubic-roots');e.key('math');e.shot('07-cubic-form')
  e.key('clear');e.key('clear');e.key('y=');e.key('clear')
  for k in ['2nd','sq','4','rpar']:e.key(k)
  e.shot('08-sqrt');e.key('clear')
  for k in ['2nd','sin','1','rpar']:e.key(k)
  e.shot('09-asin');e.key('2nd');e.key('mode');e.shot('10-cancel');e.key('clear')
 finally:e.close()
if __name__=='__main__':graph();solve()
