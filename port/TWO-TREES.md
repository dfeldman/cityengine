# Two working copies
`port-traced` (main line) and `../port-b` (branch `port-b`) let two helpers work at once. Files git does not hold are links from b to the main copy.
In b: before you start and before you hand in, `git rebase port-traced`. To hand in: tests green, then `cd ../port-traced && git merge --ff-only port-b` (only when `git status` there shows no half-done edits in the files you touch; else ask main).
Compiler cache shared by both: `export CC_DIR=/Users/dfeldman/cityengine/.claude/worktrees/port-traced/port/build/cc`.
