#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")/.."
work_dir="$(mktemp -d)"
trap 'rm -f "$work_dir/test_sketch"; rmdir "$work_dir"' EXIT
"${CXX:-g++}" -std=c++11 -pedantic -Wall -Wextra -Werror -Itests/host -I. \
  -x c++ sketch.ino tests/host/test_sketch.cpp -o "$work_dir/test_sketch"
"$work_dir/test_sketch"
python3 -m json.tool diagram.json >/dev/null
echo "OK: JSON do diagrama valido."
