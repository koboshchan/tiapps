#!/usr/bin/env python3
"""Compile ordinary Markdown + dollar LaTeX to CE Notes AppVars. No eval/exec."""
from __future__ import annotations
import argparse, ast, hashlib, json, math, re, struct, textwrap, unicodedata, zlib
from pathlib import Path
from functools import lru_cache
from markdown_it import MarkdownIt
from mdit_py_plugins.dollarmath import dollarmath_plugin
from pygments import lex
from pygments.lexers import get_lexer_by_name, TextLexer
from pygments.token import Token
from matplotlib.mathtext import MathTextParser
from matplotlib.font_manager import FontProperties
from PIL import Image

MAGIC = b"KNOTE1"
CHUNK_MAGIC = b"KNC1"
MAX_CHUNKS = 32
# Palette indices shared with the viewer.
INK, ACCENT, MUTED, RULE, PAPER, CODEBG, BLUE, GREEN, RED, PURPLE = range(10)
HEADER = struct.Struct("<6sBBHH64s")  # magic, version, chunks, height, width, title
ENTRY = struct.Struct("<8sHI")
MAX_INPUT = 2_000_000
MAX_COORD = 65000

def ascii_text(s):
    replacements = {"²": "^2", "³": "^3", "×": "*", "÷": "/", "−": "-", "π": "pi",
                    "→": "->", "≤": "<=", "≥": ">=", "°": " deg", "–": "-", "—": "--",
                    "“": '"', "”": '"', "‘": "'", "’": "'", "\u00a0": " "}
    for a, b in replacements.items():
        s = s.replace(a, b)
    return unicodedata.normalize("NFKD", s).encode("ascii", "replace").decode()

def record(kind, payload):
    if len(payload) > 59000:
        raise ValueError("One draw operation exceeds the chunk limit")
    return struct.pack("<BH", kind, len(payload)) + payload

@lru_cache(maxsize=512)
def math_bitmap(formula):
    # Matplotlib mathtext supports a useful TeX subset without invoking external TeX.
    formula = formula.strip()
    if len(formula) > 1024:
        raise ValueError("Math expression exceeds 1024 characters")
    # Render directly at LCD resolution with FreeType's monochrome rasterizer.
    # No resize, antialias, thresholded grayscale, or fractional bitmap placement.
    font = FontProperties(size=10, math_fontfamily="cm")
    try:
        bounds = MathTextParser("path").parse("$"+formula+"$", dpi=125, prop=font)
        if bounds.width>2048 or bounds.height>180:
            raise ValueError("Equation too large; split into smaller equations")
        result = MathTextParser("agg").parse(
            "$"+formula+"$", dpi=125, prop=font, antialiased=False)
    except Exception as e:
        raise ValueError(f"Unsupported LaTeX math {formula!r}: {e}") from e
    im = Image.fromarray(result.image)
    if im.width > 2048 or im.height > 180:
        raise ValueError("Equation too large. Split it into smaller equations.")
    # Native 1-bit alpha mask, MSB first. Only black ink or transparent paper.
    stride = (im.width+7)//8
    packed = bytearray(stride*im.height)
    for y in range(im.height):
        for x in range(im.width):
            value = im.getpixel((x,y))
            if value not in (0,255):
                raise ValueError("Math rasterizer returned a non-binary pixel")
            if value:
                packed[y*stride+x//8] |= 128 >> (x%8)
    return im.width, im.height, round(result.depth), bytes(packed)

def safe_function(expr):
    """Small bounded AST evaluator. Never executes Python or accesses attributes."""
    expr = expr.strip().replace(r"\left", "").replace(r"\right", "")
    for _ in range(12):
        new = re.sub(r"\\frac\{([^{}]+)\}\{([^{}]+)\}", r"((\1)/(\2))", expr)
        new = re.sub(r"\\sqrt\{([^{}]+)\}", r"sqrt(\1)", new)
        if new == expr: break
        expr = new
    expr = re.sub(r"\\(sin|cos|tan|sqrt|exp|log|ln|abs|pi)\b", r"\1", expr)
    expr = expr.replace("^", "**").replace("{", "(").replace("}", ")")
    expr = expr.replace(r"\cdot", "*").replace(r"\times", "*")
    tree = ast.parse(expr, mode="eval")
    if len(list(ast.walk(tree))) > 128:
        raise ValueError("Graph expression is too complex")
    functions = dict(sin=math.sin, cos=math.cos, tan=math.tan, sqrt=math.sqrt,
                     exp=math.exp, log=math.log, ln=math.log, abs=abs)
    def visit(n, x):
        if isinstance(n, ast.Expression): return visit(n.body, x)
        if isinstance(n, ast.Constant) and type(n.value) in (int, float):
            if abs(n.value) > 1e12: raise ValueError("Constant too large")
            return float(n.value)
        if isinstance(n, ast.Name) and n.id in ("x", "pi", "e"):
            return {"x": x, "pi": math.pi, "e": math.e}[n.id]
        if isinstance(n, ast.UnaryOp) and isinstance(n.op, (ast.UAdd, ast.USub)):
            v = visit(n.operand, x)
            return -v if isinstance(n.op, ast.USub) else v
        if isinstance(n, ast.BinOp) and isinstance(n.op, (ast.Add, ast.Sub, ast.Mult, ast.Div, ast.Pow)):
            a, b = visit(n.left, x), visit(n.right, x)
            if isinstance(n.op, ast.Add): return a + b
            if isinstance(n.op, ast.Sub): return a - b
            if isinstance(n.op, ast.Mult): return a * b
            if isinstance(n.op, ast.Div): return a / b
            if abs(b) > 32 or abs(a) > 1e12: raise ValueError("Power exceeds limit")
            v = a ** b
            if isinstance(v, complex): raise ValueError("Complex result")
            return v
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id in functions and len(n.args) == 1 and not n.keywords:
            return functions[n.func.id](visit(n.args[0], x))
        raise ValueError("Unsupported or unsafe graph expression")
    # Validate the structure even if some samples have domain errors.
    allowed = (ast.Expression, ast.Constant, ast.Name, ast.Load, ast.UnaryOp, ast.UAdd,
               ast.USub, ast.BinOp, ast.Add, ast.Sub, ast.Mult, ast.Div, ast.Pow, ast.Call)
    for n in ast.walk(tree):
        if not isinstance(n, allowed): raise ValueError("Unsupported graph syntax")
        if isinstance(n, ast.Name) and n.id not in ("x", "pi", "e", *functions):
            raise ValueError("Unknown graph name: " + n.id)
        if isinstance(n, ast.Call) and (not isinstance(n.func, ast.Name) or n.func.id not in functions or len(n.args) != 1 or n.keywords):
            raise ValueError("Unsupported graph call")
    return lambda x: visit(tree, x)

class Layout:
    def __init__(self):
        self.ops, self.y, self.width = [], 8, 300

    def text(self, x, y, s, style=0, color=INK):
        s = ascii_text(s)
        if not s: return
        # Runs bounded to keep calculator's text buffer small.
        for start in range(0, len(s), 120):
            part = s[start:start+120]
            xx = x + start * 6
            payload = struct.pack("<HHBB", xx, y, style, color) + part.encode("ascii")
            if self.ops and self.ops[-1][0] == 1:
                previous = self.ops[-1][3:]
                px,py,ps,pc = struct.unpack_from("<HHBB",previous)
                if py==y and ps==style and pc==color and px+(len(previous)-6)*6==xx and len(previous)+len(part)<=126:
                    self.ops[-1]=record(1,previous+part.encode("ascii"))
                    continue
            self.ops.append(record(1,payload))
        self.width = max(self.width, x + len(s)*6 + 12)

    def line(self, x1, y1, x2, y2, color=RULE):
        self.ops.append(record(2, struct.pack("<HHHHB", x1, y1, x2, y2, color)))

    def rect(self, x, y, w, h, color):
        self.ops.append(record(3, struct.pack("<HHHHB", x, y, w, h, color)))
        self.width = max(self.width, x+w+8)

    def bitmap(self, x, y, data):
        w, h, _, bits = data
        self.ops.append(record(4, struct.pack("<HHHH", x, y, w, h) + bits))
        self.width = max(self.width, x+w+12)

    def inline(self, children, heading=False, indent=0, left=12, right=300, cell=False):
        # Wrap at word boundaries while preserving inline emphasis and math baseline.
        items, bold = [], 0
        for t in children or []:
            if t.type == "strong_open": bold = 1; continue
            if t.type == "strong_close": bold = 0; continue
            if t.type == "math_inline":
                bm = math_bitmap(t.content)
                items.append(("math", bm, bm[0]+1, bm[1]-bm[2], bm[2], 0))
            elif t.type in ("softbreak", "hardbreak"):
                items.append(("text", " ", 6, 10, 3, bold))
            elif t.type in ("text", "code_inline", "html_inline", "image"):
                for word in re.findall(r"\s+|\S+", ascii_text(t.content)):
                    # Split very long words rather than force paragraph horizontal scroll.
                    for k in range(0, len(word), 47):
                        part = word[k:k+47]
                        items.append(("text", part, len(part)*6, 10, 3, bold))
        x0, line = left+indent, []
        used = 0
        def flush():
            nonlocal used, line
            if not line: return
            ascent = max(t[3] for t in line)
            descent = max(t[4] for t in line)
            x = x0
            for kind, value, w, asc, desc, b in line:
                yy = self.y + ascent-asc
                if kind == "math": self.bitmap(x, yy, value)
                else: self.text(x, yy, value, int(heading or b), ACCENT if heading else INK)
                x += w
            self.y += max(16, ascent+descent+3)
            used, line = 0, []
        for item in items:
            if not line and item[0] == "text" and item[1].isspace(): continue
            if used+item[2] > right-x0 and line:
                flush()
                if item[0] == "text" and item[1].isspace(): continue
            line.append(item); used += item[2]
        flush()
        self.y += 5
        if heading and not cell:
            self.line(x0, self.y-2, 300, self.y-2, RULE)
            self.y += 6

    def code(self, text, lang):
        lines = text.expandtabs(4).splitlines() or [""]
        if max(map(len, lines)) > 500:
            raise ValueError("Code line exceeds 500 columns")
        width = max(288, max(map(len, lines))*6+16)
        height = len(lines)*16+30
        self.rect(8, self.y, width, height, CODEBG)
        self.text(16, self.y+5, lang or "text", 1, MUTED)
        self.y += 23
        try: lexer = get_lexer_by_name(lang)
        except Exception: lexer = TextLexer()
        # Pygments tokens may span lines. Keep x/y advances exact.
        x, y = 16, self.y
        for tok, val in lex(text.expandtabs(4), lexer):
            color = (PURPLE if tok in Token.Keyword else GREEN if tok in Token.Literal.String
                     else RED if tok in Token.Literal.Number else MUTED if tok in Token.Comment
                     else BLUE if tok in Token.Name.Function else INK)
            pieces = ascii_text(val).split("\n")
            for i, part in enumerate(pieces):
                if i: x = 16; y += 16
                if part: self.text(x, y, part, 0, color); x += len(part)*6
        self.y += len(lines)*16+12

    def table(self, rows):
        cols = max(map(len, rows))
        rows = [r+[[]]*(cols-len(r)) for r in rows]
        def measure(cell):
            return sum(math_bitmap(t.content)[0] if t.type=="math_inline" else len(ascii_text(t.content))*6 for t in cell)
        widths=[min(224,max(64,max(measure(r[c]) for r in rows)+16)) for c in range(cols)]
        total=sum(widths)
        if total>6000: raise ValueError("Table too wide")
        cells=[]; heights=[]
        for ri,row in enumerate(rows):
            rendered=[]
            for ci,cell in enumerate(row):
                temp=Layout();temp.y=0
                temp.inline(cell,ri==0,left=0,right=widths[ci]-12,cell=True)
                rendered.append(temp)
            cells.append(rendered);heights.append(max(t.y for t in rendered)+10)
        x0,y0=12,self.y
        self.rect(x0,y0,total,heights[0],CODEBG)
        yy=y0;self.line(x0,yy,x0+total,yy)
        for ri,row in enumerate(cells):
            xx=x0
            for ci,temp in enumerate(row):
                self.line(xx,yy,xx,yy+heights[ri])
                for op in temp.ops:
                    kind=op[0];q=bytearray(op[3:])
                    x,y=struct.unpack_from("<HH",q)
                    struct.pack_into("<HH",q,0,x+xx+6,y+yy+5)
                    self.ops.append(record(kind,q))
                xx+=widths[ci]
            self.line(xx,yy,xx,yy+heights[ri])
            yy+=heights[ri];self.line(x0,yy,x0+total,yy)
        self.y=yy+12

    def graph(self, source):
        opts = dict(xmin=-5., xmax=5., ymin=-2., ymax=10.)
        functions, points, labels = [], [], []
        axes = True
        for raw in source.splitlines():
            s = raw.strip()
            if not s: continue
            if ":" in s and s.split(":",1)[0].strip() in (*opts, "axes", "xlabel", "ylabel"):
                k,v = (v.strip() for v in s.split(":",1))
                if k in opts: opts[k] = float(v)
                elif k == "axes": axes = v.lower() not in ("false","off","no","0")
                else: labels.append((k,v))
            elif re.match(r"^y\s*=",s):
                functions.append((s, safe_function(s.split("=",1)[1])))
            elif re.fullmatch(r"\(\s*[-+.\d]+\s*,\s*[-+.\d]+\s*\)", s):
                points.append(tuple(map(float,s[1:-1].split(","))))
            else: raise ValueError(f"Unrecognized graph line: {s}")
        if len(functions)>8 or len(points)>512: raise ValueError("Too many graph series/points")
        a,b,c,d = (opts[k] for k in ("xmin","xmax","ymin","ymax"))
        if not all(math.isfinite(v) and abs(v)<1e9 for v in (a,b,c,d)) or a>=b or c>=d:
            raise ValueError("Invalid graph window")
        for label,_ in functions:
            self.bitmap(12,self.y,math_bitmap(label)); self.y += math_bitmap(label)[1]+5
        x0,y0,w,h=32,self.y+6,254,128
        def xy(x,y): return round(x0+(x-a)/(b-a)*w),round(y0+h-(y-c)/(d-c)*h)
        self.rect(x0,y0,w,h,PAPER)
        for i in range(6):
            xx=x0+round(i*w/5); yy=y0+round(i*h/5)
            self.line(xx,y0,xx,y0+h,RULE); self.line(x0,yy,x0+w,yy,RULE)
        if axes and a<=0<=b: self.line(xy(0,c)[0],y0,xy(0,c)[0],y0+h,MUTED)
        if axes and c<=0<=d: self.line(x0,xy(a,0)[1],x0+w,xy(a,0)[1],MUTED)
        for idx,(_,fn) in enumerate(functions):
            prev=None
            for i in range(255):
                x=a+(b-a)*i/254
                try: y=fn(x)
                except (ValueError,OverflowError,ZeroDivisionError): y=math.nan
                if math.isfinite(y) and c<=y<=d:
                    pt=xy(x,y)
                    if prev is not None and abs(pt[1]-prev[1])<h//2:
                        self.line(*prev,*pt, [BLUE,RED,GREEN,PURPLE][idx%4])
                    prev=pt
                else: prev=None
        for x,y in points:
            if a<=x<=b and c<=y<=d:
                xx,yy=xy(x,y);self.rect(max(x0,xx-2),max(y0,yy-2),3,3,RED)
        self.text(x0,y0+h+4,f"{a:g}"); self.text(x0+w-40,y0+h+4,f"{b:g}")
        self.text(x0-24,y0,f"{d:g}",0,MUTED)
        self.y=y0+h+23
        for k,v in labels:
            bm=math_bitmap(v)
            self.bitmap(x0+w-bm[0] if k=="xlabel" else 10, y0+h+19 if k=="xlabel" else y0+h//2-6, bm)
        self.text(x0-24,y0+h-12,f"{c:g}",0,MUTED)
        self.y+=20
        self.y+=8

def layout_markdown(source):
    md=MarkdownIt("commonmark",{"html":False}).enable("table").use(dollarmath_plugin)
    tokens=md.parse(source)
    out=Layout();title=""; got_title=False; i=0; depth=0; bullet=""; heading=False; lists=[]
    while i<len(tokens):
        t=tokens[i]
        if t.type=="heading_open": heading=True
        elif t.type=="heading_close": heading=False
        elif t.type in ("bullet_list_open","ordered_list_open"):
            depth+=1
            lists.append(int(t.attrGet("start") or 1) if t.type=="ordered_list_open" else None)
        elif t.type in ("bullet_list_close","ordered_list_close"):
            depth=max(0,depth-1)
            if lists: lists.pop()
        elif t.type=="list_item_open":
            bullet="*" if not lists or lists[-1] is None else str(lists[-1])+"."
            if lists and lists[-1] is not None: lists[-1]+=1
        elif t.type=="inline":
            if heading and not got_title:
                title="".join(c.content for c in t.children or [] if c.type in ("text","code_inline"))
                got_title=True
            if bullet:
                out.text(12+max(0,depth-1)*18,out.y,bullet)
            out.inline(t.children,heading, min(depth*18,72))
            bullet=""
        elif t.type=="fence":
            lang=t.info.strip().split()[0] if t.info.strip() else ""
            if lang=="graph": out.graph(t.content)
            else: out.code(t.content,lang)
        elif t.type=="code_block": out.code(t.content,"text")
        elif t.type in ("math_block","math_block_label"):
            bm=math_bitmap(t.content);out.bitmap(max(12,(304-bm[0])//2),out.y+4,bm);out.y+=bm[1]+16
        elif t.type=="hr":
            out.line(12,out.y,300,out.y);out.y+=12
        elif t.type=="table_open":
            rows=[]; row=[]
            i+=1
            while i<len(tokens) and tokens[i].type!="table_close":
                tt=tokens[i]
                if tt.type=="tr_open": row=[]
                elif tt.type=="inline":
                    row.append(tt.children or [])
                elif tt.type=="tr_close": rows.append(row)
                i+=1
            out.table(rows)
        if out.y>MAX_COORD-200 or out.width>MAX_COORD:
            raise ValueError("Note exceeds the 65000-pixel document limit; split the note")
        i+=1
    return ascii_text(title)[:63],out

def appvar(name,payload):
    if not re.fullmatch("[A-Z][A-Z0-9]{0,7}",name): raise ValueError("Bad AppVar name")
    if len(payload)>65500: raise ValueError("AppVar too large")
    data=struct.pack("<H",len(payload))+payload
    entry=struct.pack("<HHB8sBBH",13,len(data),0x15,name.encode().ljust(8,b"\0"),0,0x80,len(data))+data
    header=b"**TI83F*\x1a\x0a\x00"+b"CE Notes converter".ljust(42,b"\0")+struct.pack("<H",len(entry))
    return header+entry+struct.pack("<H",sum(entry)&65535)

def compile_note(source,stem,outdir,chunk_size=60000,title_override=None):
    if not 512<=chunk_size<=60000: raise ValueError("Chunk size must be 512..60000")
    title,layout=layout_markdown(source)
    title=ascii_text(title_override or title or stem)[:63]
    chunks=[]; current=bytearray(CHUNK_MAGIC)
    for op in layout.ops:
        if len(op)+4>chunk_size: raise ValueError("One item is larger than --chunk-size")
        if len(current)+len(op)>chunk_size:
            chunks.append(bytes(current)); current=bytearray(CHUNK_MAGIC)
        current.extend(op)
    chunks.append(bytes(current))
    if len(chunks)>MAX_CHUNKS: raise ValueError("Note exceeds 32 chunks; split into multiple notes")
    # 24-bit stable ID, distinct type marker and hex chunk number, exactly eight chars.
    noteid=hashlib.sha256(stem.encode()).hexdigest()[:6].upper()
    meta_name="N"+noteid+"M"
    entries=[]; files=[]
    for i,chunk in enumerate(chunks):
        # 6 hex digits note ID + 1 base32 chunk digit; metadata uses full 6 digits.
        name="C"+noteid+"0123456789ABCDEFGHIJKLMNOPQRSTUV"[i]
        entries.append(ENTRY.pack(name.encode(),len(chunk),zlib.crc32(chunk)))
        path=outdir/(name+".8xv");path.write_bytes(appvar(name,chunk));files.append(path.name)
    meta=HEADER.pack(MAGIC,1,len(chunks),max(1,layout.y+8),min(65000,layout.width),
                     title.encode().ljust(64,b"\0"))+b"".join(entries)
    path=outdir/(meta_name+".8xv");path.write_bytes(appvar(meta_name,meta));files.append(path.name)
    return dict(title=title,metadata=meta_name,height=layout.y+8,width=layout.width,
                chunks=len(chunks),operations=len(layout.ops),files=files)

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("markdown",nargs="+",type=Path)
    ap.add_argument("-o","--output",type=Path,default=Path("dist/notes"))
    ap.add_argument("--chunk-size",type=int,default=60000)
    ap.add_argument("--title",help="Override title (one input only)")
    args=ap.parse_args()
    if args.title and len(args.markdown)!=1: ap.error("--title requires a single input")
    args.output.mkdir(parents=True,exist_ok=True)
    manifest=[]; ids=set()
    try:
        # Detect shortened ID collisions before writing anything.
        for path in args.markdown:
            key=hashlib.sha256(path.stem.encode()).hexdigest()[:6]
            if key in ids: raise ValueError("Duplicate note filename or note-ID collision; rename one file")
            ids.add(key)
        for path in args.markdown:
            if path.stat().st_size>MAX_INPUT: raise ValueError("Input exceeds 2 MB")
            info=compile_note(path.read_text(encoding="utf-8"),path.stem,args.output,args.chunk_size,args.title)
            manifest.append(info)
            print(f"{info['title']}: {info['chunks']} chunks, {info['operations']} draw operations")
        (args.output/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    except (ValueError,SyntaxError) as e: ap.exit(1,f"Conversion error: {e}\n")
if __name__=="__main__": main()
