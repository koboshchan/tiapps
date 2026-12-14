#!/usr/bin/env python3
"""Build a CUSTOM TI-84 CE bundle with CEdev convbin and validate with tivars."""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import zipfile
import zlib

ROOT = Path(__file__).resolve().parents[1]
LIBRARIES = ("libload", "graphx", "fileioc", "keypadc", "lcddrvce")

def validate_bundle(path, expected=None):
    from tivars import TIBundle
    from tivars.models import TI_84PCE
    with zipfile.ZipFile(path) as archive:
        names = archive.namelist()
        if len(set(names)) != len(names):
            raise ValueError("Duplicate bundle member")
        if any(Path(n).name != n or n in (".", "..") for n in names):
            raise ValueError("Bundle members must be root-level filenames")
        if archive.testzip() is not None:
            raise ValueError("ZIP CRC mismatch")
        metadata = dict(line.split(":", 1) for line in
                        archive.read("METADATA").decode("ascii").splitlines() if line)
        required = {"bundle_identifier": "TI Bundle", "bundle_format_version": "1",
                    "bundle_target_device": "84CE", "bundle_target_type": "CUSTOM"}
        if any(metadata.get(k) != v for k, v in required.items()):
            raise ValueError("Invalid TI bundle metadata")
        # tivars_lib_py TIBundle.bundle uses the uint32 sum of every member CRC
        # except _CHECKSUM itself, stored as ASCII hexadecimal with CRLF.
        checksum = sum(zlib.crc32(archive.read(n)) for n in names if n != "_CHECKSUM") & 0xFFFFFFFF
        stored = archive.read("_CHECKSUM")
        if stored != f"{checksum:x}\r\n".encode("ascii"):
            raise ValueError("Invalid TI bundle checksum")
        payloads = {n: archive.read(n) for n in names if n not in ("METADATA", "_CHECKSUM")}
        if expected is not None and payloads != expected:
            raise ValueError("Bundle payload differs from original input files")
    reference = TIBundle(name=Path(path).stem, data=Path(path).read_bytes())
    if reference.model != TI_84PCE or reference.version != 1:
        raise ValueError("Reference parser rejects model/version")
    unpacked = reference.unbundle()
    if len(unpacked) != len(payloads):
        raise ValueError("Reference parser member count differs")
    # Cross-check exact round-trip bytes, not just successful ZIP opening.
    if sorted(f.bytes() for f in unpacked) != sorted(payloads.values()):
        raise ValueError("Reference TI-file round trip differs")
    return {"metadata": metadata, "checksum": stored.decode("ascii").strip(),
            "reference": "tivars 1.1.1 TIBundle and TIFile round trip",
            "members": {n: {"bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()}
                        for n, data in payloads.items()}}

def package(program, notes, libraries, output, convbin="convbin"):
    manifest = json.loads((notes / "manifest.json").read_text())
    files = [program]
    files += [notes / name for note in manifest for name in note["files"]]
    files += [libraries / (name + ".8xv") for name in LIBRARIES]
    if len(set(p.name for p in files)) != len(files):
        raise ValueError("Duplicate input filename")
    expected = {p.name: p.read_bytes() for p in files}
    output.parent.mkdir(parents=True, exist_ok=True)
    command = [convbin, "-k", "b84", "-o", str(output)]
    for path in files:
        command += ["-i", str(path)]
    subprocess.run(command, check=True)
    report = validate_bundle(output, expected)
    report["libraries_release"] = "CE-Programming/libraries v15.0"
    report["runtime_imports"] = {"FILEIOC": 8, "GRAPHX": 14, "KEYPADC": 2, "LCDDRVCE": 0, "loader": "LibLoad"}
    report["bundle_sha256"] = hashlib.sha256(output.read_bytes()).hexdigest()
    report["bundle_bytes"] = output.stat().st_size
    output.with_suffix(".validation.json").write_text(json.dumps(report, indent=2) + "\n")
    return report

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--program", type=Path, default=ROOT / "bin/CENOTES.8xp")
    parser.add_argument("--notes", type=Path, default=ROOT / "dist/delivery")
    parser.add_argument("--libraries", type=Path, default=ROOT / "assets/clibs")
    parser.add_argument("--output", type=Path, default=ROOT / "dist/CE-Notes.b84")
    parser.add_argument("--convbin", default=shutil.which("convbin") or "convbin")
    args = parser.parse_args()
    report = package(args.program, args.notes, args.libraries, args.output, args.convbin)
    print(f"Validated {args.output}: {report['bundle_bytes']} bytes, {len(report['members'])} payload files")

if __name__ == "__main__":
    main()
