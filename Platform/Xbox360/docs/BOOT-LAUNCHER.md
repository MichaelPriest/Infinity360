# Independent boot launcher (development)
 
The launcher must remain outside version directories. Do not replace an existing
DashLaunch autoboot target until the native launcher is built and tested.
 
## Native integration requirements
 
- Resolve installation and journal roots from trusted configuration, not network input.
- Provision an explicitly verified stable package with provisionBootLauncher.
- Implement BootFlush using the verified XSDK file-handle durability API.
- Implement BootVerifyExecutable using a trusted package manifest and executable
  integrity verification; existence or an XEX magic number alone is insufficient.
- Implement BootLaunchExecutable using the existing, verified native title-launch
  mechanism. A successful launch may never return.
- Invoke launchInstalledDashboard from the independent launcher.
- Confirm the running version only after renderer, input, configuration and
  required storage initialization succeed. Do not confirm from the launcher.
- Serialize all journal writers; do not update from multiple processes concurrently.
 
## Recovery gates
 
If the journal cannot be loaded, persistence fails, or the stable executable is
invalid, stop and present a recovery screen. Do not guess a version or overwrite
the existing autoboot configuration.
 
A/B records detect accidental corruption, not malicious modification. The platform
must verify package authenticity independently. The portable storage adapter
requires a real durability callback; fflush alone is not a power-loss guarantee.
 
## Acceptance tests before deployment
 
Test stable startup, candidate confirmation, candidate crash before main,
power loss during journal write, missing USB, corrupted executable, failed
launch, corrupted journals and configuration migration on real hardware.
 
Status: portable orchestration plus an experimental XSDK build target.
Physical durability, executable trust, actual running path resolution and recovery UI remain pending.

## Experimental XSDK target

Build explicitly with `cmake --build IPTV/Cloud360/native/build --target infinity_recovery_launcher` after configuring the XSDK toolchain. Keep this executable in a separate directory; do not replace the installed dashboard or configure autoboot. The launcher reads `game:/recovery-volume.txt`, containing exactly one of hdd, usb0, usb1, usb2 followed by LF. A trusted installer must provision a verified stable package and journal before use. The launcher does not initialize missing journals. Its XEX2 magic check is structural only, not signature verification. The fsync adapter and launch transition require physical console validation. A returned launch call is treated as failure. No GPU is initialized. Do not enable automatic startup until provisioning, candidate confirmation and power-loss recovery have been tested.


## Candidate installation and preferences (0.3.97 source)

The XSDK ZIP installer extracts to a new staging directory and validates the
package before copying these existing preferences: profile (appearance,
navigation, favorites, history), collections, library/package roots, disabled
roots and scan depths. It uses a valid primary file or its .bak if absent.
It does not copy passwords, playlists, plugins, permissions or enable flags.
The candidate's MenuPreview receives exclusive copies and PreferenceBackup
retains an independent INFINITY-BACKUP-2 manifest with SHA-256 of each file
and the manifest body. An invalid or unreadable preference stops publication;
the existing dashboard is not edited. The V1 marker alone is not restorable.
The portable restore helper only creates a new directory. Manually inspect the
backup and reconfigure omitted settings before using the candidate.

A missing candidate mapping now permits a durable rollback when the stable
mapping is verified. Any conflicting mapping stops launch. The native launcher
is experimental; checksum integrity does not establish executable authenticity.
Candidate confirmation requires the actual independently resolved executable
path and successful startup checks. Version-only confirmation is not exposed
by the launcher. The native dashboard still requires manual launch from an
external manager; this release does not modify launch.ini or enable autoboot.


The unified FFmpeg build now also emits
`Infinity360-Update-XSDK-<version>.pkg` and `infinity360-update.tsv`
from the same verified distribution. Copy the TSV to the running
MenuPreview, rename the .pkg to the ID in the TSV plus .pkg,
and place it in MenuPreview/UserFiles/Store. Compare the SHA-256 and
commit with the trusted release; enable the update manually only after
verification. The update contains the same executable as the unified
distribution but intentionally omits permission markers and optional
runtime files. The matching LGPL source and relink archive remain separate.
