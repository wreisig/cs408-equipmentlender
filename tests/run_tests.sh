#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"

for tool in gcc curl; do
  if ! command -v "$tool" >/dev/null 2>&1; then
    echo "Missing required tool: $tool" >&2
    exit 1
  fi
done

work_dir="$(mktemp -d)"
trap 'rm -f "$work_dir/unity.c" "$work_dir/unity.h" "$work_dir/unity_internals.h" "$work_dir/test_database" "$work_dir/compile.log" "$work_dir/equipment-test.db" "$work_dir/equipment-test.db-shm" "$work_dir/equipment-test.db-wal"; rmdir "$work_dir"' EXIT
unity_version="v2.6.1"
unity_base="https://raw.githubusercontent.com/ThrowTheSwitch/Unity/${unity_version}/src"

for source in unity.c unity.h unity_internals.h; do
  curl --fail --silent --show-error --location \
    "${unity_base}/${source}" -o "${work_dir}/${source}"
done

if gcc -std=gnu11 -Wall -Wextra -Werror -O2 \
  -I"${work_dir}" -Iapp \
  tests/test_database.c app/database.c "${work_dir}/unity.c" \
  -lsqlite3 -o "${work_dir}/test_database" \
  >"${work_dir}/compile.log" 2>&1; then
  echo "Running Unity database tests..."
  "${work_dir}/test_database" "${work_dir}/equipment-test.db"
else
  compile_status=$?
  if [[ -s "${work_dir}/compile.log" ]]; then
    cat "${work_dir}/compile.log" >&2
  else
    echo "GCC returned failure without diagnostics; check GCC and SQLite development tools." >&2
  fi
  printf 'Unity test compilation failed with exit code %s.\n' "$compile_status" >&2
  exit "$compile_status"
fi
