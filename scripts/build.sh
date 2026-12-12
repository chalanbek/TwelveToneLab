#!/usr/bin/env bash
set -eo pipefail

DIR="$(cd "$( dirname "${BASH_SOURCE[0]}" )" >/dev/null 2>&1 && cd .. && pwd)"

cd "${DIR}"
cmake --build build -j