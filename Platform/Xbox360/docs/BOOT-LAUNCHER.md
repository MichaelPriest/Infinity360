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
 
Status: portable orchestration only. Native XSDK callbacks, launcher build target,
physical durability validation and recovery UI remain pending.

## Experimental XSDK target

Build explicitly with `cmake --build IPTV/Cloud360/native/build --target infinity_recovery_launcher` after configuring the XSDK toolchain. Keep this executable in a separate directory; do not replace the installed dashboard or configure autoboot. The launcher reads `game:/recovery-volume.txt`, containing exactly one of hdd, usb0, usb1, usb2 followed by LF. A trusted installer must provision a verified stable package and journal before use. The launcher does not initialize missing journals. Its XEX2 magic check is structural only, not signature verification. The fsync adapter and launch transition require physical console validation. A returned launch call is treated as failure. No GPU is initialized. Do not enable automatic startup until provisioning, candidate confirmation and power-loss recovery have been tested.
