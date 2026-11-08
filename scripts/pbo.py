"""Minimal Arma 3 PBO tool (stdlib only).

  python -I pbo.py list  <file.pbo>
  python -I pbo.py diff  <file.pbo> <source_folder>      # compare entries with a folder
  python -I pbo.py cat   <file.pbo> <entry\\path>         # print one entry's text
  python -I pbo.py repack <file.pbo> <source_folder> <out.pbo>
        Rebuilds the PBO with the same header, prefix and entry order, taking each
        entry's bytes from <source_folder>. Refuses if any entry is missing there.

PBO layout: header entries (name\\0 + 5 x uint32: method, orig size, reserved,
timestamp, data size), the first being a "Vers" entry followed by key\\0value\\0
properties and a final \\0; a zero terminator entry; the file data in entry order;
then \\0 + SHA-1 of everything before it.
"""
import hashlib
import os
import struct
import sys

VERS = 0x56657273
CPRS = 0x43707273


def read_cstr(buf, off):
    end = buf.index(b"\0", off)
    return buf[off:end], end + 1


def parse(path):
    with open(path, "rb") as f:
        buf = f.read()
    off = 0
    props = []
    entries = []
    while True:
        name, off = read_cstr(buf, off)
        method, orig, reserved, ts, size = struct.unpack_from("<5I", buf, off)
        off += 20
        if not name and method == VERS:
            while True:
                key, off = read_cstr(buf, off)
                if not key:
                    break
                val, off = read_cstr(buf, off)
                props.append((key, val))
            continue
        if not name:
            break
        entries.append({"name": name.decode("latin-1"), "method": method, "orig": orig,
                        "reserved": reserved, "ts": ts, "size": size})
    for e in entries:
        e["data"] = buf[off:off + e["size"]]
        off += e["size"]
    stored = buf[off + 1:off + 21] if len(buf) >= off + 21 else b""
    ok = stored == hashlib.sha1(buf[:off]).digest()
    return props, entries, ok


def src_path(folder, entry):
    return os.path.join(folder, entry.replace("\\", os.sep))


def cmd_list(pbo):
    props, entries, ok = parse(pbo)
    for k, v in props:
        print(f"prop {k.decode()} = {v.decode()}")
    print(f"checksum valid: {ok}")
    for e in entries:
        flag = " (compressed)" if e["method"] == CPRS else ""
        print(f"{e['size']:>9}  {e['name']}{flag}")
    print(f"{len(entries)} entries")


def cmd_diff(pbo, folder):
    _, entries, _ = parse(pbo)
    names = set()
    same = 0
    for e in entries:
        names.add(e["name"].lower())
        p = src_path(folder, e["name"])
        if not os.path.isfile(p):
            print(f"MISSING in folder: {e['name']}")
            continue
        with open(p, "rb") as f:
            data = f.read()
        if e["method"] == CPRS:
            print(f"compressed, not compared: {e['name']}")
        elif data == e["data"]:
            same += 1
        else:
            print(f"DIFFERS: {e['name']}  (pbo {len(e['data'])} B, folder {len(data)} B)")
    for root, _, files in os.walk(folder):
        for fn in files:
            rel = os.path.relpath(os.path.join(root, fn), folder).replace(os.sep, "\\")
            if rel.lower() not in names and rel != "$PREFIX$":
                print(f"ONLY in folder: {rel}")
    print(f"{same} of {len(entries)} entries identical")


def cmd_cat(pbo, entry):
    _, entries, _ = parse(pbo)
    for e in entries:
        if e["name"].lower() == entry.lower():
            sys.stdout.write(e["data"].decode("utf-8", "replace"))
            return
    sys.exit(f"no entry {entry}")


def cmd_repack(pbo, folder, out):
    props, entries, _ = parse(pbo)
    if any(e["method"] == CPRS for e in entries):
        sys.exit("refusing: PBO has compressed entries")
    for e in entries:
        p = src_path(folder, e["name"])
        if not os.path.isfile(p):
            sys.exit(f"refusing: {e['name']} missing from folder")
        with open(p, "rb") as f:
            e["data"] = f.read()
        e["orig"], e["size"] = 0, len(e["data"])
    hdr = bytearray()
    hdr += b"\0" + struct.pack("<5I", VERS, 0, 0, 0, 0)
    for k, v in props:
        hdr += k + b"\0" + v + b"\0"
    hdr += b"\0"
    for e in entries:
        hdr += e["name"].encode("latin-1") + b"\0"
        hdr += struct.pack("<5I", 0, e["orig"], e["reserved"], e["ts"], e["size"])
    hdr += b"\0" + struct.pack("<5I", 0, 0, 0, 0, 0)
    body = bytes(hdr) + b"".join(e["data"] for e in entries)
    with open(out, "wb") as f:
        f.write(body + b"\0" + hashlib.sha1(body).digest())
    print(f"wrote {out} ({len(entries)} entries, {len(body) + 21} bytes)")


if __name__ == "__main__":
    cmd, *args = sys.argv[1:]
    {"list": cmd_list, "diff": cmd_diff, "cat": cmd_cat, "repack": cmd_repack}[cmd](*args)
