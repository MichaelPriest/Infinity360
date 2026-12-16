#!/usr/bin/env python3
"""Generate the ZIP and TSV consumed by the dashboard's local update screen.

Use the verified full distribution of the *same* build. The candidate package
contains no permission markers, profiles, scripts, playlists or user data.
"""
import hashlib
import re
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

REQUIRED = (
    "default.xex", "VERSION.txt", "BUILD-COMMIT.txt", "home.tga", "cacert.pem",
    "MenuPreview/infinity-preview.txt",
)
MAX_PACKAGE = 64 * 1024 * 1024
MAX_EXPANDED = 128 * 1024 * 1024


def build_dashboard_update(install: Path, version: str, commit: str):
    if not re.fullmatch(r"[0-9]{1,6}\.[0-9]{1,6}\.[0-9]{1,6}", version) or len(version) > 16:
        raise ValueError("Invalid dashboard version")
    if not re.fullmatch(r"[0-9a-f]{40}", commit):
        raise ValueError("Invalid build commit")
    package = install.with_name(f"Infinity360-Update-XSDK-{version}.pkg")
    manifest = install.with_name("infinity360-update.tsv")
    if package.exists() or manifest.exists():
        raise FileExistsError("Refuse to replace an existing update artifact")
    with ZipFile(install) as full:
        names = full.namelist()
        if len(names) != len(set(name.casefold() for name in names)):
            raise ValueError("Duplicate paths in full distribution")
        if any(name not in names for name in REQUIRED):
            raise ValueError("Required dashboard update content missing")
        if full.read("VERSION.txt") != (version + "\n").encode() or full.read("BUILD-COMMIT.txt") != (commit + "\n").encode():
            raise ValueError("Distribution identity mismatch")
        if not 4096 <= full.getinfo("default.xex").file_size <= MAX_EXPANDED:
            raise ValueError("Invalid executable length")
        with full.open("default.xex") as exe:
            if exe.read(4) != b"XEX2":
                raise ValueError("Invalid executable magic")
        if full.read("MenuPreview/infinity-preview.txt") != b"INFINITY360-XSDK-PREVIEW\n":
            raise ValueError("Invalid dashboard marker")
        if not 18 <= full.getinfo("home.tga").file_size <= 8*1024*1024 or not 1024 <= full.getinfo("cacert.pem").file_size <= 1024*1024:
            raise ValueError("Invalid dashboard resource lengths")
        licenses = sorted(name for name in names if name.startswith("Licenses/") and not name.endswith("/"))
        # A candidate must contain corresponding FFmpeg notices; full source
        # and relink materials remain in the complementary release archive.
        if "Licenses/FFmpeg-LGPL-2.1.txt" not in licenses:
            raise ValueError("Missing FFmpeg license")
        if any(not re.fullmatch(r"Licenses/[A-Za-z0-9_.-]{1,42}", name) for name in licenses):
            raise ValueError("Unexpected license path")
        selected = list(REQUIRED) + licenses
        if sum(full.getinfo(name).file_size for name in selected) > MAX_EXPANDED:
            raise ValueError("Candidate exceeds bounded expanded size")
        # Claim the path exclusively before registering it for cleanup.
        handle=package.open("xb")
        manifest_created=False
        try:
            with handle, ZipFile(handle, "w", ZIP_DEFLATED) as candidate:
                for name in selected:
                    candidate.writestr(name, full.read(name))
                candidate.writestr("MenuPreview/UserFiles/", "")
                candidate.writestr("LEIA-ME.txt", (
                    "Candidata FFmpeg integrada. Inicie default.xex externamente; nao altere o boot.\n"
                    "Preferencias conhecidas sao migradas pelo instalador. Permissoes e recursos opcionais exigem configuracao local.\n"
                    f"Material LGPL e relink: Infinity360-IPTV-FFmpeg-{version}-candidate.zip da mesma release.\n"
                ))
            with ZipFile(package) as candidate:
                if candidate.testzip() is not None or candidate.read("default.xex") != full.read("default.xex"):
                    raise ValueError("Candidate content verification failed")
            raw = package.read_bytes()
            if not 4096 <= len(raw) <= MAX_PACKAGE:
                raise ValueError("Candidate exceeds dashboard manifest limits")
            with manifest.open("x", encoding="ascii", newline="\n") as out:
                manifest_created=True
                out.write(f"infinity-{commit[:12]}\t{version}\t{len(raw)}\t{hashlib.sha256(raw).hexdigest()}\n")
        except BaseException:
            # Build directories are exclusive. Never delete pre-existing files.
            package.unlink(missing_ok=True)
            if manifest_created:
                manifest.unlink(missing_ok=True)
            raise
    return package, manifest
