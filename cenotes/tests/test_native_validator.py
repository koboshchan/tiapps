"""ASan/UBSan harness compiled from the viewer's actual binary-record validator."""
from pathlib import Path
import random
import shutil
import subprocess
import tempfile
import unittest
class NativeValidatorTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which("cc"),"C host compiler unavailable")
    def test_decoder_bounds_with_sanitizers(self):
        root=Path(__file__).resolve().parents[1]
        src=(root/"src/main.c").read_text()
        start=src.index("static bool valid_ops(")
        end=src.index("\nstatic bool load_note",start)
        code="#include <stdint.h>\n#include <stdbool.h>\n#include <stdio.h>\n#include <stdlib.h>\n"
        code+="static uint16_t u16(const uint8_t*p){return (uint16_t)p[0]|(uint16_t)p[1]<<8;}\n"
        code+=src[start:end]
        code+="""
int main(void) {
    uint8_t *buf=malloc(65535);
    for(unsigned size=4;size<512;size++){
        for(unsigned i=0;i<size;i++)buf[i]=(uint8_t)(rand()%256);
        (void)valid_ops(buf,size);
    }
    unsigned types[]={1,2,3,4,5,255};
    for(unsigned t=0;t<6;t++)for(unsigned len=0;len<512;len++){
        buf[4]=types[t];buf[5]=len&255;buf[6]=len>>8;
        for(unsigned i=7;i<519;i++)buf[i]=(uint8_t)rand();
        (void)valid_ops(buf,519);
    }
    if(!valid_ops(buf,4))return 2;
    free(buf);return 0;
}
"""
        with tempfile.TemporaryDirectory() as td:
            c=Path(td)/"validate.c";exe=Path(td)/"validate"
            c.write_text(code)
            subprocess.run(["cc","-std=c99","-fsanitize=address,undefined","-g","-O1",str(c),"-o",str(exe)],check=True,capture_output=True)
            subprocess.run([str(exe)],check=True,capture_output=True)
if __name__=="__main__":unittest.main()
