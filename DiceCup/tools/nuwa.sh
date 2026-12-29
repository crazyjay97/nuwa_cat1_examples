#!/bin/sh
# Prefer the release binaries in a sibling Nuwa checkout.
set -eu
cd "$(dirname "$0")/.."
bin=../../nuwa/target/release/nuwa
if [ ! -x "$bin" ]; then bin=nuwa; fi
if [ -x "$HOME/tools/nuwa/zig/zig" ] && [ -z "${NUWA_ZIG:-}" ]; then
    export NUWA_ZIG="$HOME/tools/nuwa/zig/zig"
fi
if [ -d "$HOME/tools/nuwa/arm-runtime" ] && [ -z "${NUWA_ARM_RUNTIME:-}" ]; then
    export NUWA_ARM_RUNTIME="$HOME/tools/nuwa/arm-runtime"
fi
exec "$bin" cat1 "$@"
