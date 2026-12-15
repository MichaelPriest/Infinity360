"""Check direct imports before linking. Optional XAM ordinals are resolved at runtime."""
from pathlib import Path
import argparse

parser = argparse.ArgumentParser()
parser.add_argument("sdk", type=Path)
parser.add_argument("--power", action="store_true")
parser.add_argument("--smc", action="store_true")
parser.add_argument("--smb", action="store_true")
parser.add_argument("--prepare", action="store_true", help="Extend the build checkout before libxsdk is compiled")
args = parser.parse_args()
imports = set()
for line in (args.sdk / "imports/imports.txt").read_text().splitlines():
    fields = line.partition("#")[0].split()
    if len(fields) >= 3 and fields[1].startswith("0x"):
        imports.add((fields[0], int(fields[1], 16), fields[2]))
required = {
    ("xam.xex", 0x191, "XamInputGetState"),
    ("xam.xex", 0x1a4, "XamLoaderLaunchTitle"),
    ("xam.xex", 0x210, "XamUserGetSigninState"),
    ("xam.xex", 0x227, "XamUserGetSigninInfo"),
    ("xam.xex", 0x25a, "XamContentClose"),
    ("xam.xex", 0x28a, "XamNotifyCreateListener"),
    ("xam.xex", 0x28b, "XNotifyGetNext"),
    ("xam.xex", 0x2bc, "XamShowSigninUI"),
    ("xam.xex", 0x2ec, "XamIsUIActive"),
    ("xboxkrnl.exe", 0x195, "XexGetModuleHandle"),
    ("xboxkrnl.exe", 0x197, "XexGetProcedureAddress"),
}
if args.smb:
    required.add(("xboxkrnl.exe", 0x18a, "XeCryptRandom"))
base = required.copy()
if args.power:
    required.add(("xboxkrnl.exe", 0x028, "HalReturnToFirmware"))
if args.smc:
    required.add(("xboxkrnl.exe", 0x029, "HalSendSMCMessage"))
missing = required - imports
if args.prepare and missing and not missing.intersection(base):
    additions = []
    for module, ordinal, name in sorted(missing):
        if any(n == name or (m, o) == (module, ordinal) for m, o, n in imports):
            raise SystemExit(f"Conflicting SDK import for {name}")
        additions.append(f"{module}  0x{ordinal:03X}  {name}")
    manifest = args.sdk / "imports/imports.txt"
    with manifest.open("a") as out:
        out.write("\n" + "\n".join(additions) + "\n")
    missing.clear()
if missing:
    raise SystemExit("Missing XSDK imports: " + ", ".join(
        f"{module} 0x{ordinal:03X} {name}" for module, ordinal, name in sorted(missing)))
print(f"Verified {len(required)} dashboard imports in XSDK manifest")
