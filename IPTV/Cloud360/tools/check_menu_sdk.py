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
# XAM sockets, DNS and asynchronous event handling used by XSDK.
required.update({
    ("xboxkrnl.exe", 0x0CF, "NtClose"),
    ("xboxkrnl.exe", 0x0D1, "NtCreateEvent"),
    ("xboxkrnl.exe", 0x0FD, "NtWaitForSingleObjectEx"),
    ("xam.xex", 0x001, "NetDll_WSAStartup"),
    ("xam.xex", 0x002, "NetDll_WSACleanup"),
    ("xam.xex", 0x003, "NetDll_socket"),
    ("xam.xex", 0x004, "NetDll_closesocket"),
    ("xam.xex", 0x005, "NetDll_shutdown"),
    ("xam.xex", 0x006, "NetDll_ioctlsocket"),
    ("xam.xex", 0x007, "NetDll_setsockopt"),
    ("xam.xex", 0x008, "NetDll_getsockopt"),
    ("xam.xex", 0x009, "NetDll_getsockname"),
    ("xam.xex", 0x00A, "NetDll_getpeername"),
    ("xam.xex", 0x00B, "NetDll_bind"),
    ("xam.xex", 0x00C, "NetDll_connect"),
    ("xam.xex", 0x00D, "NetDll_listen"),
    ("xam.xex", 0x00E, "NetDll_accept"),
    ("xam.xex", 0x00F, "NetDll_select"),
    ("xam.xex", 0x012, "NetDll_recv"),
    ("xam.xex", 0x014, "NetDll_recvfrom"),
    ("xam.xex", 0x016, "NetDll_send"),
    ("xam.xex", 0x018, "NetDll_sendto"),
    ("xam.xex", 0x01B, "NetDll_WSAGetLastError"),
    ("xam.xex", 0x033, "NetDll_XNetStartup"),
    ("xam.xex", 0x034, "NetDll_XNetCleanup"),
    ("xam.xex", 0x043, "NetDll_XNetDnsLookup"),
    ("xam.xex", 0x044, "NetDll_XNetDnsRelease"),
    ("xam.xex", 0x049, "NetDll_XNetGetTitleXnAddr"),
    ("xam.xex", 0x04B, "NetDll_XNetGetEthernetLinkStatus"),
    ("xam.xex", 0x04E, "NetDll_XNetGetOpt"),
})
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
