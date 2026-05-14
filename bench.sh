#!/usr/bin/env bash
N=${1:-3}

echo "Running $N times..."
for i in $(seq 1 $N); do
    ./build/itch 2>/dev/null | grep -E "Wall time|Messages/sec" | tr '\n' '\t'
    echo
done | sort -k3 -n