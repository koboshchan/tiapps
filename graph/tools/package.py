#!/usr/bin/env python3
"""Validate and package the two archived programs. No ROMs, states or USB."""
from pathlib import Path
import hashlib,struct,zipfile,json
ROOT=Path(__file__).resolve().parents[1]
out=ROOT/'dist/release';out.mkdir(parents=True,exist_ok=True)
manifest={}
with zipfile.ZipFile(out/'graph-solve.zip','w',zipfile.ZIP_DEFLATED) as z:
 for name in ['GRAPH','SOLVE']:
  p=ROOT/'bin'/(name+'.8xp');b=p.read_bytes()
  assert b[:8]==b'**TI83F*'
  size=struct.unpack_from('<H',b,53)[0]
  assert len(b)==55+size+2
  assert sum(b[55:-2])&65535==struct.unpack_from('<H',b,len(b)-2)[0]
  assert b[60:68].rstrip(b'\0').decode()==name
  assert b[69]&128
  manifest[name]=dict(bytes=len(b),sha256=hashlib.sha256(b).hexdigest(),archived=True)
  z.write(p,p.name);(out/p.name).write_bytes(b)
 z.write(ROOT/'GUIDE.md','README.md')
 z.write(ROOT/'GUIDE.md','GUIDE.md')
 for name in ['LICENSE','THIRD_PARTY.md','licenses/LGPL-3.0.txt','licenses/GPL-3.0.txt','third_party/README.md','third_party/cedev-v15.0-source.tar.gz']:
  z.write(ROOT.parent/name,name)
 z.write(ROOT/'assets/Cozette-LICENSE','licenses/Cozette-LICENSE')
 for p in (ROOT/'assets/clibs').iterdir():
  if p.is_file():
   if p.name=='README.md':z.writestr('optional-libraries/README.md',p.read_text().replace('../../../THIRD_PARTY.md','../THIRD_PARTY.md'))
   else:z.write(p,'optional-libraries/'+p.name)
 z.writestr('manifest.json',json.dumps(manifest,indent=2)+'\n')
(out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
print(json.dumps(manifest,indent=2))
print(out/'graph-solve.zip')
