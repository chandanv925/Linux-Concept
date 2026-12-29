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

ready=false
for _ in $(seq 1 50); do
    if grep -q "waiting for signals" "$output_file"; then
        ready=true
        break
    fi

    if ! kill -0 "$pid" 2>/dev/null; then
        wait "$pid"
        cat "$output_file"
        exit 1
    fi

    sleep 0.02
done

if [ "$ready" != true ]; then
    echo "signal_interrupt did not become ready" >&2
    kill -TERM "$pid" 2>/dev/null || true
    wait "$pid" 2>/dev/null || true
    exit 1
fi

kill -USR1 "$pid"
sleep 0.2
kill -TERM "$pid"

wait "$pid"
cat "$output_file"

grep -q "SIGUSR1 count=1" "$output_file"
