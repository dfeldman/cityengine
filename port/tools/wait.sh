#!/bin/bash
# tools/wait.sh FILE [words] — waits until FILE exists (or holds the words), at most 4 minutes a call: a helper's history stays cached for 5.
#   exit 0: there; exit 9: not yet, call it again (up to about 10 times; a longer wait is a reason to write the note and end)
f=$1; w=$2; for i in $(seq 80); do if [ -n "$w" ]; then grep -q -- "$w" "$f" 2>/dev/null && { tail -3 "$f"; exit 0; }; else [ -s "$f" ] && { echo "there: $f"; exit 0; }; fi; sleep 3; done
echo "not yet: $f"; tail -1 "$f" 2>/dev/null | cut -c1-160; exit 9
