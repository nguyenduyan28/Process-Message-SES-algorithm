#!/usr/bin/env bash
set -euo pipefail

IDS=("$@")

if [[ ${#IDS[@]} -eq 0 ]]; then
  echo "Usage: $0 <id> [id...]" >&2
  exit 1
fi

logs=()
for id in "${IDS[@]}"; do
  logs+=("logs/process_${id}.log")
done

echo "Tailing: ${logs[*]}"
tail -F "${logs[@]}"
