import hashlib
from pathlib import Path
import random
import sys
import tempfile
from zipfile import ZipFile

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"IPTV/Cloud360/tools"))
from package_dashboard_update import build_dashboard_update

version="0.3.97"
commit="0123456789abcdef0123456789abcdef01234567"
rng=random.Random(360)
xex=b"XEX2"+rng.randbytes(8192)
with tempfile.TemporaryDirectory() as td:
    root=Path(td)
    full=root/"full.zip"
    with ZipFile(full,"w") as z:
        z.writestr("default.xex",xex)
        z.writestr("VERSION.txt",version+"\n")
        z.writestr("BUILD-COMMIT.txt",commit+"\n")
        z.writestr("home.tga",bytes(18))
        z.writestr("cacert.pem",bytes(1024))
        z.writestr("MenuPreview/infinity-preview.txt","INFINITY360-XSDK-PREVIEW\n")
        z.writestr("Licenses/FFmpeg-LGPL-2.1.txt","fixture")
        z.writestr("MenuPreview/enable-file-writes.txt","ENABLE-FILE-WRITES\n")
        z.writestr("MenuPreview/aurorax-profile.txt","T\t1\n")
        z.writestr("MenuPreview/credentials.txt","secret")
    try:
        build_dashboard_update(full,version,"f"*40)
    except ValueError:
        pass
    else:
        raise AssertionError("Wrong commit was accepted")
    package, manifest=build_dashboard_update(full,version,commit)
    raw=package.read_bytes()
    assert manifest.read_text().strip().split("\t")==[
        "infinity-"+commit[:12],version,str(len(raw)),hashlib.sha256(raw).hexdigest()]
    with ZipFile(package) as z:
        assert z.testzip() is None and z.read("default.xex")==xex
        assert "MenuPreview/UserFiles/" in z.namelist()
        assert "MenuPreview/aurorax-profile.txt" not in z.namelist()
        assert not any("enable-" in n or "credentials" in n for n in z.namelist())
    try:
        build_dashboard_update(full,version,commit)
    except FileExistsError:
        pass
    else:
        raise AssertionError("Existing package was replaced")
print("PASS: unified dashboard update manifest and package")
