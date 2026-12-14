import importlib.util
from io import BytesIO
from pathlib import Path
import tempfile
import unittest
import zipfile

ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("package",ROOT/"tools/package.py")
p=importlib.util.module_from_spec(spec);spec.loader.exec_module(p)
try:
    from tivars import TIBundle, TIFile
except ImportError:
    TIBundle=None

@unittest.skipUnless(TIBundle,"Install requirements-dev.txt for reference bundle tests")
class BundleTests(unittest.TestCase):
    def reference(self):
        source=ROOT/"assets/clibs/keypadc.8xv"
        b=TIBundle.bundle([TIFile.open(str(source))])
        return b.bytes(), source.read_bytes()
    def test_accept_reference_implementation(self):
        data,original=self.reference()
        with tempfile.TemporaryDirectory() as td:
            path=Path(td)/"test.b84";path.write_bytes(data)
            report=p.validate_bundle(path)
            self.assertEqual(len(report["members"]),1)
    def test_reject_bad_checksum(self):
        data,_=self.reference()
        with tempfile.TemporaryDirectory() as td:
            path=Path(td)/"test.b84"
            with zipfile.ZipFile(BytesIO(data)) as src,zipfile.ZipFile(path,"w") as dst:
                for name in src.namelist():
                    dst.writestr(name,b"0\r\n" if name=="_CHECKSUM" else src.read(name))
            with self.assertRaisesRegex(ValueError,"checksum"):
                p.validate_bundle(path)
    def test_reject_missing_or_changed_payload(self):
        data,_=self.reference()
        with tempfile.TemporaryDirectory() as td:
            path=Path(td)/"test.b84";path.write_bytes(data)
            with self.assertRaisesRegex(ValueError,"payload"):
                p.validate_bundle(path,{})
