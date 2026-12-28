"""Exercise the complete host staging pipeline without a PowerPC toolchain.

Only SDK binaries, source archiving and relinking are simulated. The actual
packager, ZIP creation, catalog checks, SHA-256 and update builder all run.
Fixture executables are not runnable or distributed.
"""
import hashlib
from pathlib import Path
import random
import re
import sys
import tempfile
from unittest.mock import patch
from zipfile import ZipFile

repo = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(repo / "IPTV/Cloud360/tools"))
import package_ffmpeg_probe as packager

commit = "0123456789abcdef0123456789abcdef01234567"
version = re.search(
    r'#define\s+INFINITY360_VERSION\s+"([0-9.]+)"',
    (repo / "Platform/Xbox360/InfinityVersion.h").read_text()
).group(1)
xex = b"XEX2" + random.Random(360).randbytes(8192)


def sha(data):
    return hashlib.sha256(data).hexdigest()


with tempfile.TemporaryDirectory(prefix="infinity-ffmpeg-packaging-test-") as tmp:
    root = Path(tmp)
    paths = {name: root / name for name in
             ("build", "ffmpeg", "ffbuild", "sdk", "toolchain", "tls", "curl", "miniz")}
    for path in paths.values():
        path.mkdir()
    stage = root / f"Infinity360-IPTV-FFmpeg-{version}-candidate"

    def put(directory, name, data=b"fixture\n"):
        path = paths[directory] / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)

    put("build", "CMakeCache.txt", b"INFINITY_EXPERIMENTAL_MENU_SMB:BOOL=OFF\n")
    for name in packager.TARGETS:
        put("build", name + ".xex", xex)
    put("build", "object.o")
    for name in packager.FFLIBS:
        put("build", name)
    for name in ("config.h", "config_components.h", "ffbuild/config.mak"):
        put("ffbuild", name)
    put("sdk", "imports/imports.txt")
    for directory, name in (("ffmpeg", "COPYING.LGPLv2.1"), ("ffmpeg", "LICENSE.md"),
                            ("sdk", "LICENSE"), ("tls", "LICENSE"),
                            ("curl", "COPYING"), ("miniz", "LICENSE")):
        put(directory, name)
    put("tls", "programs/xsdk/cacert.pem",
        (b"-----BEGIN CERTIFICATE-----\n" + b"A" * 100 + b"\n-----END CERTIFICATE-----\n") * 12)

    def mock_commands(*args, **kwargs):
        if args[0] == "ninja":
            name = args[-1]
            assert name in packager.TARGETS
            return (f"powerpc-xsdk-elf-g++ object.o -Wl,--start-group "
                    f"libavformat.a libavcodec.a libavutil.a -Wl,--end-group -o {name}\n")
        if args[0] == "git" and args[-2:] == ("rev-parse", "HEAD"):
            return commit + "\n"
        raise AssertionError(f"Unexpected command: {args}")

    def mock_external(args, **kwargs):
        if args[0] == "git" and "archive" in args:
            kwargs["stdout"].write(b"fixture source archive")
        elif args[0] == "tar":
            Path(args[3]).write_bytes(b"fixture TLS source archive")
        elif args[0] == sys.executable and Path(args[1]).name == "relink_ffmpeg_probe.py":
            for name in packager.TARGETS:
                (stage / "relink" / (name + ".xex")).write_bytes(xex)
                (stage / "relink" / (name + ".elf")).write_bytes(b"fixture ELF")
        else:
            raise AssertionError(f"Unexpected external command: {args}")

    argv = ["package_ffmpeg_probe.py"]
    for name, path in dict(paths, repo=repo, stage=stage).items():
        argv.extend(["--" + name, str(path)])
    with patch.object(sys, "argv", argv), patch.object(packager, "run", mock_commands), \
         patch.object(packager.subprocess, "run", mock_external):
        packager.main()

    install = root / f"Infinity360-{version}-Xbox360.zip"
    candidate = stage.with_name(stage.name + ".zip")
    update = root / f"Infinity360-Update-XSDK-{version}.pkg"
    manifest = root / "infinity360-update.tsv"
    assert install.with_name(install.name + ".sha256").read_text() == (
        f"{sha(install.read_bytes())}  {install.name}\n")
    with ZipFile(candidate) as archive, ZipFile(install) as full, ZipFile(update) as package:
        assert archive.testzip() is None and full.testzip() is None and package.testzip() is None
        for line in archive.read("SHA256SUMS.txt").decode().splitlines():
            digest, path = line.split("  ", 1)
            assert sha(archive.read(path)) == digest, path
        assert archive.read("bin/default.xex") == full.read("default.xex") == package.read("default.xex") == xex
        for line in full.read("MenuPreview/infinity360-providers.tsv").decode().splitlines():
            if line and not line.startswith("#"):
                provider, _, _, size, expected_sha = line.split("\t")
                path = f"MenuPreview/StoreCatalogs/{provider}.tsv"
                data = full.read(path)
                assert len(data) == int(size) and sha(data) == expected_sha
                assert archive.read("bin/" + path) == data
                assert path not in package.namelist()
        assert full.read("MenuPreview/playlist.m3u") == (repo / "Platform/Xbox360/ReleaseDefaults/playlist.m3u").read_bytes()
        assert "MenuPreview/playlist.m3u" not in package.namelist()
    assert manifest.read_text().strip().split("\t") == [
        "infinity-" + commit[:12], version, str(update.stat().st_size), sha(update.read_bytes())
    ]
print("PASS: FFmpeg staging, full ZIP, catalog pins, checksums and dashboard update (host fixtures)")
