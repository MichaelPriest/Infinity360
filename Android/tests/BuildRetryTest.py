"""Exercise the CI wrapper without contacting Maven, waiting or assembling an APK."""
import os
from pathlib import Path
import subprocess
import tempfile

wrapper = Path(__file__).resolve().parents[1] / "tools/assemble_debug.sh"
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    gradle = root / "gradle"
    sleep = root / "sleep"
    gradle.write_text("""#!/bin/bash
[[ "$*" == *":app:assembleDebug :app:assembleDebugAndroidTest" ]] || exit 71
echo run >> "$TRACE"
if (( $(wc -l < "$TRACE") > FAILURES )); then exit 0; fi
echo "$MESSAGE" >&2
exit 12
""")
    sleep.write_text("#!/bin/bash\necho \"$1\" >> \"$TRACE.wait\"\n")
    gradle.chmod(0o700)
    sleep.chmod(0o700)
    for status, failures, expected, waits in [
        (429, 1, 0, ["30"]), (503, 3, 12, ["30", "60"]),
        (404, 1, 12, []), (None, 1, 12, []), (None, 0, 0, []),
    ]:
        trace = root / f"{status}-{failures}"
        message = (f"Could not GET 'https://example.invalid/lib.pom'. Received status code {status} from server"
                   if status else "Compilation error")
        env = dict(os.environ, PATH=tmp + os.pathsep + os.environ["PATH"], MESSAGE=message,
                   TRACE=str(trace), FAILURES=str(failures))
        result = subprocess.run(["bash", str(wrapper), ":app:assembleDebugAndroidTest"],
                                capture_output=True, env=env, text=True)
        assert result.returncode == expected, result
        assert trace.read_text().splitlines() == ["run"] * (1 + len(waits))
        delays = Path(str(trace)+".wait")
        assert (delays.read_text().splitlines() if delays.exists() else []) == waits
print("Gradle retry tests passed")
