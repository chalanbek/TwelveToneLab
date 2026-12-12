#!/usr/bin/env bash
set -oe pipefail

DIR="$(cd "$( dirname "${BASH_SOURCE[0]}" )" >/dev/null 2>&1 && cd .. && pwd)"

cd "${DIR}"

rm -rf build CMakeFiles lib bin
cmake . -B build
./scripts/build.sh