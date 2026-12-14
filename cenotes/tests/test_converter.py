import importlib.util
import math
import struct
import tempfile
import unittest
import zlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("convert",ROOT/"tools/convert.py")
c=importlib.util.module_from_spec(spec);spec.loader.exec_module(c)
def payload(path):
    raw=path.read_bytes()
    assert raw[:8]==b"**TI83F*"
    assert struct.unpack_from("<H",raw,53)[0]==len(raw)-57
    assert sum(raw[55:-2])&65535==struct.unpack_from("<H",raw,len(raw)-2)[0]
    assert struct.unpack_from("<H",raw,72)[0]==len(raw)-76
    return raw[74:-2]
def ops(data):
    assert data[:4]==c.CHUNK_MAGIC
    at=4
    while at<len(data):
        kind,size=struct.unpack_from("<BH",data,at);at+=3
        assert size<=len(data)-at
        yield kind,data[at:at+size]
        at+=size
    assert at==len(data)
class ConverterTests(unittest.TestCase):
    def test_appvar_container(self):
        with tempfile.TemporaryDirectory() as td:
            p=Path(td)/"HELLO.8xv";p.write_bytes(c.appvar("HELLO",b"abc"))
            self.assertEqual(payload(p),b"abc")
    def test_invalid_appvar_name(self):
        for name in ["hello","123ABC","TOOLONGGG","A/B",""]:
            with self.assertRaises(ValueError):c.appvar(name,b"data")
    def test_metadata_and_chunk_checksums(self):
        with tempfile.TemporaryDirectory() as td:
            d=Path(td);result=c.compile_note("# Hello\n\nWorld","hello",d)
            meta=payload(d/(result["metadata"]+".8xv"))
            magic,v,n,h,w,title=c.HEADER.unpack_from(meta)
            self.assertEqual((magic,v,n,title.rstrip(b"\0")),(b"KNOTE1",1,1,b"Hello"))
            for at in range(c.HEADER.size,len(meta),c.ENTRY.size):
                name,size,crc=c.ENTRY.unpack_from(meta,at)
                chunk=payload(d/(name.decode()+".8xv"))
                self.assertEqual(len(chunk),size);self.assertEqual(zlib.crc32(chunk),crc)
                self.assertTrue(list(ops(chunk)))
    def test_multi_chunk(self):
        with tempfile.TemporaryDirectory() as td:
            r=c.compile_note("# Big\n\n"+("hello world "*25+"\n\n")*15,"large",Path(td),1024)
            self.assertGreater(r["chunks"],1);self.assertLessEqual(r["chunks"],32)
            for name in r["files"]:
                data=payload(Path(td)/name)
                if data.startswith(c.CHUNK_MAGIC):self.assertLessEqual(len(data),1024);list(ops(data))
    def test_too_many_chunks(self):
        with tempfile.TemporaryDirectory() as td:
            with self.assertRaisesRegex(ValueError,"32 chunks"):
                c.compile_note("# Big\n\n"+("words "*20+"\n\n")*200,"large",Path(td),512)
    def test_chunk_size_limits(self):
        for size in (0,511,60001):
            with tempfile.TemporaryDirectory() as td:
                with self.assertRaises(ValueError):c.compile_note("# A","a",Path(td),size)
    def test_graph_latex(self):
        f=c.safe_function(r"\sin(x) + \frac{x^2}{2}")
        self.assertAlmostEqual(f(2),math.sin(2)+2)
        self.assertEqual(c.safe_function(r"\sqrt{x^2}")(3),3)
    def test_graph_no_execution(self):
        for bad in ["__import__('os').system('id')","x.__class__","[x][0]","lambda: 1","open('a')","sin(x,x)"]:
            with self.subTest(bad=bad):
                with self.assertRaises((ValueError,SyntaxError)):c.safe_function(bad)
    def test_graph_domain_and_window(self):
        c.layout_markdown("~~~graph\ny = 1/x\nxmin: -1\nxmax: 1\n~~~")
        with self.assertRaises(ValueError):c.layout_markdown("~~~graph\ny=x\nxmin: 2\nxmax: 1\n~~~")
    def test_math_packing(self):
        w,h,d,bits=c.math_bitmap(r"\frac{-b\pm\sqrt{b^2-4ac}}{2a}")
        self.assertEqual(len(bits),((w+7)//8)*h)
        self.assertGreater(h,15);self.assertGreater(d,0);self.assertTrue(any(bits))
    def test_math_is_native_binary_mask_without_resizing(self):
        import inspect
        source=inspect.getsource(c.math_bitmap)
        self.assertIn("antialiased=False",source)
        self.assertNotIn(".resize(",source)
        self.assertNotIn("math_to_image",source)
        w,h,depth,bits=c.math_bitmap(r"\frac{1}{2}+x^2")
        self.assertEqual(len(bits),((w+7)//8)*h)
        # Padding bits cannot accidentally draw beyond an equation's width.
        if w%8:
            self.assertTrue(all((bits[(y+1)*((w+7)//8)-1]&((1<<(8-w%8))-1))==0
                                for y in range(h)))
        _,layout=c.layout_markdown("$$\n\\sqrt{x^2+1}\n$$")
        self.assertTrue(any(op[0]==4 for op in layout.ops))
        self.assertFalse(any(op[0]==5 for op in layout.ops))

    def test_radicals_use_compact_consistent_math_font(self):
        from matplotlib import rc_context
        # At native resolution, a simple root should not grow a tall ascender.
        for formula in (r"\sqrt{x}",r"\sqrt{x^2+1}"):
            plain=c.math_bitmap(formula[6:-1])
            radical=c.math_bitmap(formula)
            self.assertLessEqual(radical[1],plain[1]+10)
        formula=r"\sqrt{b^2-4ac}"
        c.math_bitmap.cache_clear()
        expected=c.math_bitmap(formula)
        c.math_bitmap.cache_clear()
        with rc_context({"mathtext.fontset":"stix","font.size":24}):
            self.assertEqual(c.math_bitmap(formula),expected)
    def test_math_greek_and_scripts(self):
        for formula in [r"\alpha+\beta",r"x_i^2",r"\sqrt{x}",r"\sum_{i=0}^n i",r"\int_0^\pi \sin(x)\, dx"]:
            self.assertTrue(c.math_bitmap(formula)[3])
    def test_inline_and_display_math(self):
        title,l=c.layout_markdown("# Notes\n\nInline $x^2$.\n\n$$\n\\frac{1}{2}\n$$")
        self.assertEqual(sum(op[0]==4 for op in l.ops),2)
    def test_math_error_clear(self):
        with self.assertRaisesRegex(ValueError,"Unsupported LaTeX"):c.math_bitmap(r"\notACommand{x}")
    def test_cozette_metrics_and_wrap(self):
        _,l=c.layout_markdown("one two three "*30)
        for op in l.ops:
            if op[0]==1:
                x=struct.unpack_from("<H",op,3)[0]
                self.assertLessEqual(x+(len(op)-9)*6,300)
    def test_code_languages_and_long_line(self):
        for lang,code in [("python","def f():\n    return 4\n"),("java","class A { int n = 4; }"),
                          ("c","int main(void) { return 0; }"),("cpp","auto n = 2;"),("js","const n = 2;")]:
            _,l=c.layout_markdown("~~~"+lang+"\n"+code+"\n~~~")
            colors={op[8] for op in l.ops if op[0]==1}
            self.assertGreater(len(colors),1);self.assertTrue(any(op[0]==3 for op in l.ops))
        _,l=c.layout_markdown("~~~text\n"+"x"*100+"\n~~~")
        self.assertGreater(l.width,600)
    def test_gfm_table_math_and_bold(self):
        _,l=c.layout_markdown("| A | B |\n| --- | --- |\n| $x^2$ | **bold** |")
        self.assertTrue(any(op[0]==4 for op in l.ops));self.assertTrue(any(op[0]==2 for op in l.ops))
    def test_ordered_list_and_fallback_title(self):
        title,l=c.layout_markdown("3. Three\n4. Four\n")
        self.assertEqual(title,"")
        texts=[op[9:].decode() for op in l.ops if op[0]==1]
        self.assertIn("3.",texts);self.assertIn("4.",texts)
        with tempfile.TemporaryDirectory() as td:
            r=c.compile_note("Just text","filename-note",Path(td))
            self.assertEqual(r["title"],"filename-note")
    def test_unicode_fallback(self):
        self.assertEqual(c.ascii_text("x² ≤ π"),"x^2 <= pi")
    def test_notes_have_distinct_names(self):
        with tempfile.TemporaryDirectory() as td:
            a=c.compile_note("# A","a",Path(td));b=c.compile_note("# B","b",Path(td))
            self.assertFalse(set(a["files"])&set(b["files"]))
    def test_samples(self):
        for path in (ROOT/"samples").glob("*.md"):
            with tempfile.TemporaryDirectory() as td:
                r=c.compile_note(path.read_text(),path.stem,Path(td))
                self.assertGreater(r["operations"],100)
if __name__=="__main__":unittest.main()
