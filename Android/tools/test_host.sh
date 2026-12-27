#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
classes="$(mktemp -d)"
trap 'rm -rf "$classes"' EXIT
src=app/src/main/java/com/infinity360/remote
javac -encoding UTF-8 -d "$classes" "$src"/{CatalogPages,RemoteProtocol,XboxFtpClient}.java tests/{XboxFtpClient,RemoteProtocol}Test.java
java -cp "$classes" com.infinity360.remote.XboxFtpClientTest
java -cp "$classes" com.infinity360.remote.RemoteProtocolTest
python3 tests/BuildRetryTest.py
python3 tests/StringsTest.py
