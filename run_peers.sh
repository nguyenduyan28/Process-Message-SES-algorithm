#!/usr/bin/env bash
set -euo pipefail

CONFIG="config.json"
LIMIT=""
IDS=()

while [[ $# -gt 0 ]]; do
  case "$1" in
    -c|--config)
      CONFIG=$2; shift 2;;
    --limit)
      LIMIT=$2; shift 2;;
    *)
      IDS+=("$1"); shift 1;;
  esac
done

BIN=${SES_BIN:-./build/ses_sim}

if [[ ! -x "$BIN" ]]; then
  echo "Binary not found at '$BIN'. Build first (e.g., cmake --build ./build)." >&2
  exit 1
fi

if [[ ! -f "$CONFIG" ]]; then
  echo "Config file '$CONFIG' not found." >&2
  exit 1
fi

if [[ ${#IDS[@]} -eq 0 ]]; then
  if ! command -v python3 >/dev/null 2>&1; then
    echo "python3 required to read IDs from config.json when none are provided." >&2
    exit 1
  fi
  ids_output=$(python3 - <<PY
import json
with open("$CONFIG") as f:
    data=json.load(f)
ids=[str(p["id"]) for p in data.get("peers",[])]
print("\n".join(ids))
PY
)
  IDS=()
  while IFS= read -r id; do
    [[ -n "$id" ]] && IDS+=("$id")
  done <<<"$ids_output"
fi

if [[ -n "$LIMIT" ]]; then
  IDS=("${IDS[@]:0:$LIMIT}")
fi

mkdir -p run_logs
: > run_logs/pids

echo "Starting peers: ${IDS[*]}"
for id in "${IDS[@]}"; do
  log="run_logs/ses_${id}.out"
  echo "  id=$id -> $log"
  "$BIN" --id "$id" --config "$CONFIG" >"$log" 2>&1 &
  echo "$id:$!" >> run_logs/pids
done

echo "Launched. PID list stored in run_logs/pids"
