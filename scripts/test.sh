#!/usr/bin/env bash
set -oe pipefail

DIR="$(cd "$( dirname "${BASH_SOURCE[0]}" )" >/dev/null 2>&1 && cd .. && pwd)"

cd "${DIR}"

CTEST_ARGS=(--test-dir build --output-on-failure)

if [[ $# -gt 0 ]]; then
  TESTS_REGEX="$(IFS='|'; echo "$*")"
  CTEST_ARGS+=(-R "${TESTS_REGEX}")
fi

ctest "${CTEST_ARGS[@]}"