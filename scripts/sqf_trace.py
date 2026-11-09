"""Static native-port map for an SQF mod: for every .sqf file, list the engine commands it
uses (with their handler RVA from the command table), the namespace variables it reads and
writes, and the external mod functions it depends on. One pass gives the whole port checklist
without running anything.

Usage:
  python -I sqf_trace.py <commands.csv> <mod source folder> [out.md]

<commands.csv> is notes/sqf-commands-<build>.csv (from CommandTable.java).
"""
import csv
import os
import re
import sys
from collections import defaultdict

IDENT = re.compile(r"(?<![A-Za-z0-9_])([A-Za-z_][A-Za-z0-9_]*)")
STR = r'"([^"]*)"'
SET_VAR = re.compile(r"setVariable\s*\[\s*" + STR, re.I)
GET_VAR = re.compile(r"getVariable\s*(?:\[\s*)?" + STR, re.I)
# External mod functions: anything *_fnc_* or a known mod prefix, minus the mod's own (HMN_).
FNC = re.compile(r"\b([A-Za-z][A-Za-z0-9]*_fnc_[A-Za-z0-9_]+)\b")
ACE = re.compile(r"\b(ace_[A-Za-z0-9_]+)\b")
OWN_PREFIXES = ("HMN_", "HMON_")
EVENT = re.compile(r'addEventHandler\s*\[\s*"([^"]+)"|addMissionEventHandler\s*\[\s*"([^"]+)"', re.I)


def load_commands(csv_path):
    cmds = {}  # lowercase name -> (kind, handler_rva)
    with open(csv_path, newline="", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            cmds.setdefault(r["name"].lower(), (r["kind"], r["handler_rva"]))
    return cmds


def analyze(text, cmds):
    idents = [m.group(1) for m in IDENT.finditer(text)]
    used = {}
    for w in idents:
        lw = w.lower()
        if lw in cmds:
            used[lw] = cmds[lw]
    sets = sorted(set(m.group(1) for m in SET_VAR.finditer(text)))
    gets = sorted(set(m.group(1) for m in GET_VAR.finditer(text)))
    fns = set(m.group(1) for m in FNC.finditer(text))
    fns |= set(m.group(1) for m in ACE.finditer(text))
    ext = sorted(f for f in fns if not f.upper().startswith(OWN_PREFIXES))
    events = sorted(set((m.group(1) or m.group(2)) for m in EVENT.finditer(text)))
    return used, sets, gets, ext, events


def main():
    cmds = load_commands(sys.argv[1])
    root = sys.argv[2]
    out = sys.argv[3] if len(sys.argv) > 3 else None

    files = []
    for dp, _, fns in os.walk(root):
        for fn in fns:
            if fn.lower().endswith(".sqf"):
                files.append(os.path.join(dp, fn))
    files.sort()

    all_cmds = {}
    ext_tally = defaultdict(int)
    var_w, var_r = set(), set()
    lines = []
    for path in files:
        with open(path, encoding="utf-8", errors="replace") as f:
            text = f.read()
        used, sets, gets, ext, events = analyze(text, cmds)
        all_cmds.update(used)
        for v in sets:
            var_w.add(v)
        for v in gets:
            var_r.add(v)
        for e in ext:
            ext_tally[e] += 1
        rel = os.path.relpath(path, root)
        lines.append(f"## {rel}\n")
        lines.append(f"- commands ({len(used)}): " + ", ".join(sorted(used)) + "\n")
        if sets:
            lines.append(f"- setVariable: " + ", ".join(sets) + "\n")
        if gets:
            lines.append(f"- getVariable: " + ", ".join(gets) + "\n")
        if ext:
            lines.append(f"- external fns: " + ", ".join(ext) + "\n")
        if events:
            lines.append(f"- event handlers: " + ", ".join(events) + "\n")
        lines.append("")

    # classify external deps by mod
    def mod_of(fn):
        u = fn.upper()
        if u.startswith("ACE_"):
            return "ACE"
        if u.startswith("CBA_"):
            return "CBA"
        if u.startswith("BIS_"):
            return "vanilla (BIS_fnc)"
        if u.startswith("JN_") or u.startswith("A3A"):
            return "Antistasi"
        if u.startswith("TFAR"):
            return "TFAR"
        return "other"
    by_mod = defaultdict(list)
    for fn in sorted(ext_tally):
        by_mod[mod_of(fn)].append(f"{fn}({ext_tally[fn]})")

    header = []
    header.append("# Hamon native-port map\n")
    header.append(f"{len(files)} files, {len(all_cmds)} unique engine commands, "
                  f"{len(var_w)} variables written, {len(var_r)} read, "
                  f"{len(ext_tally)} external functions.\n")
    header.append("## Engine commands used (name -> kind, handler RVA)\n")
    for name in sorted(all_cmds):
        kind, rva = all_cmds[name]
        header.append(f"- `{name}` {kind} {rva}\n")
    header.append("\n## External dependencies by mod\n")
    for mod in sorted(by_mod):
        header.append(f"### {mod}\n" + ", ".join(by_mod[mod]) + "\n\n")
    header.append("## Variables written (the compatibility protocol)\n")
    header.append(", ".join(sorted(var_w)) + "\n\n")
    header.append("# Per file\n")

    report = "".join(header) + "\n".join(lines)
    if out:
        with open(out, "w", encoding="utf-8") as f:
            f.write(report)
        print("wrote", out)
    # summary to stdout
    print(f"files={len(files)} commands={len(all_cmds)} vars_written={len(var_w)} "
          f"vars_read={len(var_r)} external_fns={len(ext_tally)}")
    print("external deps by mod:")
    for mod in sorted(by_mod):
        print(f"  {mod}: {len(by_mod[mod])}")


if __name__ == "__main__":
    main()
