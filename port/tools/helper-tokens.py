#!/usr/bin/env python3
"""helper-tokens.py SESSION.jsonl [--since ISO-TIME]: tokens per subagent of a Claude Code session, as a Markdown table.

Reads the transcripts beside the session (<session>/subagents/agent-*.jsonl). Each reply is counted once (by message id).
"""
import glob, json, os, re, sys

main = sys.argv[1]
since = sys.argv[sys.argv.index("--since") + 1] if "--since" in sys.argv else ""
KEYS = ("input_tokens", "cache_creation_input_tokens", "cache_read_input_tokens", "output_tokens")


def rows(path):
    for line in open(path, errors="replace"):
        try:
            yield json.loads(line)
        except ValueError:
            pass


def usage(path):
    """Sums over replies; the last copy of a message id has its final numbers."""
    by, first, last, tools = {}, "", "", set()
    for r in rows(path):
        t = r.get("timestamp", "")
        first = first or t
        last = t or last
        m = r.get("message") or {}
        if r.get("type") != "assistant" or not m.get("usage") or t < since:
            continue
        by[m.get("id")] = m["usage"]
        tools |= {c["id"] for c in m.get("content", []) if isinstance(c, dict) and c.get("type") == "tool_use"}
    s = [sum(u.get(k) or 0 for u in by.values()) for k in KEYS]
    peak = max((sum(u.get(k) or 0 for k in KEYS[:3]) for u in by.values()), default=0)
    return s, len(by), len(tools), peak, first, last


names, call = {}, {}
for r in rows(main):
    for c in (r.get("message") or {}).get("content") or []:
        if not isinstance(c, dict):
            continue
        if c.get("type") == "tool_use" and c.get("name") == "Agent":
            call[c["id"]] = c["input"].get("description", "")
        if c.get("type") == "tool_result" and c.get("tool_use_id") in call:
            found = re.search(r"agentId: (\w+)", json.dumps(c.get("content")))
            if found:
                names[found[1]] = call[c["tool_use_id"]]

f = lambda n: f"{n / 1e6:.2f} M" if n >= 1e6 else f"{n / 1e3:.0f} k"
table = []
for p in glob.glob(os.path.join(main[:-6], "subagents", "agent-*.jsonl")):
    ident = os.path.basename(p)[6:-6]
    s, n, tools, peak, first, last = usage(p)
    if n:
        table.append((first, names.get(ident, ident), s, n, tools, peak, last))
table.sort()
s, n, tools, peak, first, last = usage(main)
table.append(("", "(main session)", s, n, tools, peak, last))
print("| Helper | Replies | Tool calls | Fresh input | Written to cache | Read from cache | Output | Largest context |\n|---|---|---|---|---|---|---|---|")
tot = [0] * 4
for _, name, s, n, tools, peak, _ in table:
    tot = [a + b for a, b in zip(tot, s)]
    print(f"| {name} | {n} | {tools} | " + " | ".join(map(f, s)) + f" | {f(peak)} |")
print("| **All** | | | " + " | ".join(map(f, tot)) + " | |")
