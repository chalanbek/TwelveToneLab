#!/usr/bin/env bash

DIR="$(cd "$( dirname "${BASH_SOURCE[0]}" )" >/dev/null 2>&1 && cd .. && pwd)"

echo -e "Все строки в .h / .cpp файлах:"
find "$DIR/src" \( -name "*.h" -o -name "*.cpp" \) -type f -print0 | xargs -0 cat | wc -l


echo -e "Строки в .h / .cpp файлах без учета тестов:"
find "$DIR/src" \( -name "*.h" -o -name "*.cpp" \) -type f \
    -not -path "*/tests/*" -print0 | xargs -0 cat | wc -l