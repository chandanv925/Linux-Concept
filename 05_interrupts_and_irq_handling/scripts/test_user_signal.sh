#!/usr/bin/env bash

set -euo pipefail

module_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
example_dir="$module_dir/examples"
output_file="$(mktemp)"

cleanup() {
    rm -f "$example_dir/signal_interrupt"
    rm -f "$output_file"
}
trap cleanup EXIT

make -C "$example_dir" all >/dev/null

"$example_dir/signal_interrupt" >"$output_file" 2>&1 &
pid=$!

sleep 0.2
kill -USR1 "$pid"
sleep 0.2
kill -TERM "$pid"

wait "$pid"
cat "$output_file"

grep -q "SIGUSR1 count=1" "$output_file"
