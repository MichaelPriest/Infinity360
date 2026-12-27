#!/usr/bin/env bash
# Retry dependency transport errors only. Keep the Gradle cache between attempts.
set -euo pipefail
cd "$(dirname "$0")/.."
log="$(mktemp)"
trap 'rm -f "$log"' EXIT
for attempt in 1 2 3; do
    if gradle --no-daemon --console plain :app:assembleDebug "$@" 2>&1 | tee "$log"; then
        exit 0
    else
        results=("${PIPESTATUS[@]}")
    fi
    if ((results[1] != 0)); then exit "${results[1]}"; fi
    if ((attempt == 3)) || ! grep -Eq "Could not (GET|HEAD) .*Received status code (429|500|502|503|504) " "$log"; then
        exit "${results[0]}"
    fi
    delay=$((attempt * 30))
    echo "Falha temporária no download de dependências. Nova tentativa em ${delay}s."
    sleep "$delay"
done
