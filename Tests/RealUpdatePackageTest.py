"""Exercise a generated distribution with the actual portable ZIP installer.

Runs in a private temporary directory. Never executes an Xbox binary.
"""
import hashlib
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from zipfile import ZipFile

probe, distribution, package, manifest = map(Path, sys.argv[1:])
probe = probe.resolve()
identity, version, size, digest = manifest.read_text(encoding="ascii").strip().split("\t")
assert re.fullmatch(r"infinity-[0-9a-f]{12}", identity)
assert re.fullmatch(r"[0-9]{1,6}\.[0-9]{1,6}\.[0-9]{1,6}", version)
payload = package.read_bytes()
assert len(payload) == int(size) and hashlib.sha256(payload).hexdigest() == digest
with ZipFile(distribution) as full, ZipFile(package) as candidate:
    assert full.testzip() is None and candidate.testzip() is None
    for name in ("default.xex", "VERSION.txt", "BUILD-COMMIT.txt", "home.tga", "cacert.pem"):
        assert full.read(name) == candidate.read(name), name
    executable = full.read("default.xex")
    assert executable[:4] == b"XEX2"
    count = struct.unpack_from(">I", executable, 20)[0]
    assert count <= 256
    execution = [offset for key, offset in
                 (struct.unpack_from(">II", executable, 24 + i * 8) for i in range(count))
                 if key == 0x00040006]
    assert len(execution) == 1
    assert struct.unpack_from(">I", executable, execution[0]+12)[0] == 0x494E4635
    assert full.read("VERSION.txt").decode().strip() == version
    assert "infinity-" + full.read("BUILD-COMMIT.txt").decode().strip()[:12] == identity
with tempfile.TemporaryDirectory(prefix="infinity-release-test-") as td:
    root = Path(td)
    store = root / "UserFiles" / "Store"
    store.mkdir(parents=True)
    (store / "fixture.pkg").write_bytes(b"fixture")
    shutil.copyfile(package, store / package.name)
    shutil.copyfile(manifest, root / "infinity360-update.tsv")
    (root / "enable-store-install.txt").write_text("ENABLE-STORE-INSTALL\n")
    (root / "enable-dashboard-update.txt").write_text("ENABLE-DASHBOARD-UPDATE\n")
    (root / "aurorax-profile.txt").write_text("T\t1\n")
    (root / "aurorax-collections.txt.bak").write_text("Demo")
    (root / "credentials.txt").write_text("fixture")
    (root / "default.xex").write_bytes(b"ORIGINAL")
    # The probe additionally validates manual opening and rejects corruption
    # of the XEX, resources, manifest, package and permission markers.
    subprocess.run([probe, root, "0"*64, "ok", "dashboard"], check=True)
    installed = root / "UserFiles" / "DashboardVersions" / identity
    assert (installed / "default.xex").read_bytes() == executable
    assert (root / "default.xex").read_bytes() == b"ORIGINAL"
    assert (root / "aurorax-profile.txt").read_text() == "T\t1\n"
    assert (installed / "PreferenceBackup/backup-complete.dat").is_file()
    assert (installed / "MenuPreview/aurorax-profile.txt").read_text() == "T\t1\n"
    assert (installed / "MenuPreview/aurorax-collections.txt").read_text() == "Demo"
    assert not (installed / "MenuPreview/credentials.txt").exists()
    assert not (installed / "MenuPreview/enable-dashboard-update.txt").exists()
print("PASS: actual unified package accepted by native installer in an isolated fixture")
