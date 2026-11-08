"""List the SQF commands a mod uses, matched against command names in the engine exe.

Usage: python -I sqf_commands.py <arma3_x64.exe> <folder with .sqf files> [out.csv]

Every SQF command is registered with its name as a plain string, so any identifier
in the scripts that also exists as a string in the exe is (almost certainly) a
command. Prints command, uses, files, and the RVA(s) where its name lives in the exe.
"""
import collections
import csv
import os
import re
import struct
import sys

IDENT = re.compile(rb"(?<![A-Za-z0-9_])[A-Za-z][A-Za-z0-9_]*")
SKIP_PREFIX = ("hmn_", "hmon_", "bis_fnc", "cba_", "ace_", "tfar_", "a3a_")


def sections(pe):
    e = struct.unpack_from("<I", pe, 0x3C)[0]
    nsec, opt_size = struct.unpack_from("<H", pe, e + 6)[0], struct.unpack_from("<H", pe, e + 20)[0]
    off = e + 24 + opt_size
    out = []
    for i in range(nsec):
        name, vs, va, rs, raw = struct.unpack_from("<8sIIII", pe, off + 40 * i)
        out.append((name.rstrip(b"\0").decode(), va, vs, raw, rs))
    return out


def engine_strings(exe):
    """Map lowercase string -> list of (RVA, exact spelling) for short ASCII strings in .rdata."""
    with open(exe, "rb") as f:
        pe = f.read()
    found = collections.defaultdict(list)
    for name, va, vs, raw, rs in sections(pe):
        if name not in (".rdata", ".data"):
            continue
        blob = pe[raw:raw + rs]
        for m in re.finditer(rb"(?<![\x20-\x7e])([A-Za-z][A-Za-z0-9_]{1,48})\x00", blob):
            s = m.group(1)
            found[s.lower().decode()].append((va + m.start(1), s.decode()))
    return found


def main(exe, folder, out=None):
    names = engine_strings(exe)
    uses = collections.Counter()
    files = collections.defaultdict(set)
    for root, _, fns in os.walk(folder):
        for fn in fns:
            if not fn.lower().endswith(".sqf"):
                continue
            with open(os.path.join(root, fn), "rb") as f:
                text = f.read()
            text = re.sub(rb"//[^\n]*|/\*.*?\*/", b" ", text, flags=re.S)  # drop comments
            for m in IDENT.finditer(text):
                w = m.group().lower().decode()
                if w.startswith(SKIP_PREFIX) or w not in names:
                    continue
                uses[w] += 1
                files[w].add(fn)
    rows = []
    for w, n in uses.most_common():
        hits = names[w]
        spelling = next((s for _, s in hits if s.lower() == w and s != w), hits[0][1])
        rvas = " ".join(f"0x{r:x}" for r, _ in hits[:4]) + (" ..." if len(hits) > 4 else "")
        rows.append((spelling, n, len(files[w]), len(hits), rvas))
    print(f"{'command':28} {'uses':>5} {'files':>5} {'strs':>4}  string RVAs")
    for r in rows:
        print(f"{r[0]:28} {r[1]:>5} {r[2]:>5} {r[3]:>4}  {r[4]}")
    print(f"\n{len(rows)} distinct commands")
    if out:
        with open(out, "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["command", "uses", "files", "string_count", "string_rvas"])
            w.writerows(rows)


if __name__ == "__main__":
    main(*sys.argv[1:])
