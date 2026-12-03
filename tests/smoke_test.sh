#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
  echo "Usage: bash tests/smoke_test.sh BASE_URL" >&2
  exit 2
fi

base_url="${1%/}"
if ! command -v curl >/dev/null 2>&1; then
  echo "Missing required tool: curl" >&2
  exit 1
fi

check_body() {
  local path="$1"
  local expected="$2"
  local body
  body="$(curl --fail --silent --show-error --max-time 10 "${base_url}${path}")"
  if [[ "$body" != *"$expected"* ]]; then
    printf 'FAIL %s: expected response to contain: %s\n' "$path" "$expected" >&2
    exit 1
  fi
  printf 'PASS %s\n' "$path"
}

check_status() {
  local path="$1"
  local expected="$2"
  local actual
  shift 2
  actual="$(curl --silent --show-error --max-time 10 --output /dev/null \
    --write-out '%{http_code}' "$@")"
  if [[ "$actual" != "$expected" ]]; then
    printf 'FAIL %s: expected HTTP %s, got %s\n' "$path" "$expected" "$actual" >&2
    exit 1
  fi
  printf 'PASS %s returns HTTP %s\n' "$path" "$expected"
}

check_body "/api/health" '"status":"ok"'
check_body "/api/database" '"initial_tables":5'
check_body "/" "Equipment Lending Dashboard"
check_body "/equipment" "Equipment Catalog"
check_body "/equipment/1" "Analog Synthesizer"
check_body "/manage" "Equipment Management"
check_body "/loans" "Loan Records"
check_body "/maintenance" "Maintenance Records"
check_body "/about" "About the Lending Library"
check_body "/api/equipment/search?name=laptop" "Laptop Computer"
check_status "/api/equipment/search?status=Unavailable" 400 \
  "${base_url}/api/equipment/search?status=Unavailable"
check_status "/api/equipment" 400 -X POST -d "name=" \
  "${base_url}/api/equipment"
