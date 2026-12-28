#!/usr/bin/env bash

set -euo pipefail

printf '%s\n' '=== /proc/interrupts ==='
cat /proc/interrupts

printf '\n%s\n' '=== /proc/softirqs ==='
cat /proc/softirqs

printf '\n%s\n' '=== interrupt columns from /proc/stat ==='
grep '^intr ' /proc/stat

printf '\n%s\n' '=== IRQ affinity directories ==='
for irq_dir in /proc/irq/*; do
    [ -d "$irq_dir" ] || continue
    irq="${irq_dir##*/}"
    [ "$irq" = "*" ] && continue

    printf '\nIRQ %s\n' "$irq"
    if [ -r "$irq_dir/smp_affinity_list" ]; then
        printf '  affinity list: '
        cat "$irq_dir/smp_affinity_list"
    fi
    if [ -r "$irq_dir/smp_affinity" ]; then
        printf '  affinity mask: '
        cat "$irq_dir/smp_affinity"
    fi
done
