#!/bin/sh
set -eu

cd "$(dirname "$0")/.."
config=${1:-Debug}

# Regenerate before compiling so new source files join the build immediately.
./scripts/generate.sh "$config"

jobs=$(sysctl -n hw.logicalcpu)
target=$(echo "$config" | tr '[:upper:]' '[:lower:]')

exec make -C build -j"$jobs" config="$target"
