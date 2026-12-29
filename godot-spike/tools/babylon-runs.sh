#!/bin/zsh
# Babylon baselines for the Godot spike: N rides at the Louvre, measure only. Output: one "baseline {...}" line per run.
cd "$(dirname $0)/../.."
for r in "$@"; do
  echo "== $r"
  node godot-spike/tools/dump-scene.mjs --nodump --settle=150 --secs=30 ${=r} 2>&1 | grep -E "^(baseline|unnamed)" | cut -c1-900
done
