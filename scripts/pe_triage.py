"""Quick PE triage: sections + entropy, imports, TLS callbacks, debug/PDB info.

Usage: python -I pe_triage.py <path-to-exe>

Stdlib only, so it runs anywhere. High-entropy executable sections or odd
section names (.vmp0, .themida, .enigma, ...) usually mean a packer or
protector, which would make static analysis much harder.
"""
import math
import struct
import sys


def entropy(data: bytes) -> float:
    if not data:
        return 0.0
    counts = [0] * 256
    for b in data:
        counts[b] += 1
    n = len(data)
    return -sum(c / n * math.log2(c / n) for c in counts if c)


def main(path: str) -> None:
    with open(path, "rb") as f:
        pe = f.read()

    e_lfanew = struct.unpack_from("<I", pe, 0x3C)[0]
    assert pe[e_lfanew:e_lfanew + 4] == b"PE\0\0", "not a PE file"
    coff = e_lfanew + 4
    machine, nsec, timestamp, _, _, opt_size, chars = struct.unpack_from("<HHIIIHH", pe, coff)
    opt = coff + 20
    magic = struct.unpack_from("<H", pe, opt)[0]
    is64 = magic == 0x20B
    entry_rva = struct.unpack_from("<I", pe, opt + 16)[0]
    image_base = struct.unpack_from("<Q" if is64 else "<I", pe, opt + 24)[0]
    dll_chars = struct.unpack_from("<H", pe, opt + (70 if is64 else 70))[0]
    dd_off = opt + (112 if is64 else 96)
    dirs = [struct.unpack_from("<II", pe, dd_off + 8 * i) for i in range(16)]

    secs = []
    sec_off = opt + opt_size
    for i in range(nsec):
        name, vsize, va, rsize, raw = struct.unpack_from("<8sIIII", pe, sec_off + 40 * i)
        sc = struct.unpack_from("<I", pe, sec_off + 40 * i + 36)[0]
        secs.append((name.rstrip(b"\0").decode(errors="replace"), va, vsize, raw, rsize, sc))

    def rva2off(rva):
        for _, va, vs, raw, rs, _ in secs:
            if va <= rva < va + max(vs, rs):
                return raw + (rva - va)
        return None

    def cstr(off):
        return pe[off:pe.index(b"\0", off)].decode(errors="replace")

    print(f"file:        {path}")
    print(f"arch:        {'x64' if is64 else 'x86'} (machine 0x{machine:x})")
    print(f"timestamp:   {timestamp} (0x{timestamp:x})")
    print(f"image base:  0x{image_base:x}   entry RVA: 0x{entry_rva:x}")
    print(f"ASLR:        {'yes' if dll_chars & 0x40 else 'no'}   CFG: {'yes' if dll_chars & 0x4000 else 'no'}")
    entry_sec = next((s[0] for s in secs if s[1] <= entry_rva < s[1] + s[2]), "?")
    print(f"entry in:    {entry_sec}")

    print("\nsections:")
    print(f"  {'name':10} {'RVA':>10} {'vsize':>10} {'rawsize':>10} {'entropy':>8}  flags")
    for name, va, vs, raw, rs, sc in secs:
        flags = ("R" if sc & 0x40000000 else "-") + ("W" if sc & 0x80000000 else "-") + ("X" if sc & 0x20000000 else "-")
        ent = entropy(pe[raw:raw + rs])
        warn = "  <-- high entropy, executable" if ent > 7.2 and "X" in flags else ""
        print(f"  {name:10} {va:>#10x} {vs:>#10x} {rs:>#10x} {ent:>8.2f}  {flags}{warn}")

    imp_rva = dirs[1][0]
    print("\nimports:")
    if imp_rva and (off := rva2off(imp_rva)) is not None:
        while True:
            oft, _, _, name_rva, ft = struct.unpack_from("<IIIII", pe, off)
            if not name_rva:
                break
            dll = cstr(rva2off(name_rva))
            thunk = rva2off(oft or ft)
            count = 0
            names = []
            step = 8 if is64 else 4
            while thunk is not None:
                v = struct.unpack_from("<Q" if is64 else "<I", pe, thunk)[0]
                if not v:
                    break
                count += 1
                if not v >> (63 if is64 else 31):
                    names.append(cstr(rva2off(v & 0x7FFFFFFF) + 2))
                thunk += step
            sample = ", ".join(names[:6]) + (" ..." if len(names) > 6 else "")
            print(f"  {dll:28} {count:5}  {sample}")
            off += 20

    tls_rva = dirs[9][0]
    if tls_rva and (off := rva2off(tls_rva)) is not None:
        cb_va = struct.unpack_from("<Q" if is64 else "<I", pe, off + (24 if is64 else 12))[0]
        n = 0
        if cb_va and (cb := rva2off(cb_va - image_base)) is not None:
            while struct.unpack_from("<Q" if is64 else "<I", pe, cb + n * (8 if is64 else 4))[0]:
                n += 1
        print(f"\nTLS callbacks: {n}")
    else:
        print("\nTLS callbacks: none")

    dbg_rva, dbg_size = dirs[6]
    print("\ndebug directory:")
    if dbg_rva and (off := rva2off(dbg_rva)) is not None:
        for i in range(dbg_size // 28):
            _, _, _, _, typ, size, _, raw = struct.unpack_from("<IIHHIIII", pe, off + 28 * i)
            if typ == 2 and pe[raw:raw + 4] == b"RSDS":
                print(f"  CodeView PDB: {cstr(raw + 24)}")
            else:
                print(f"  type {typ}, {size} bytes")
    else:
        print("  none")

    rtti = pe.count(b".?AV")
    print(f"\nRTTI class type descriptors ('.?AV'): ~{rtti}")


if __name__ == "__main__":
    main(sys.argv[1])
