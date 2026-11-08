// Recover the SQF command table: every nular / unary / binary command the engine
// registers at startup, with its native handler RVA and argument / return types.
//
// The engine has no static command table. Registration functions build descriptors
// on the stack with three constructors, then hand them to the game state:
//   nular  (this, GameType* ret, char* name, handler, ...)
//   unary  (this, GameType* ret, char* name, handler, GameType* arg, argName, ...)
//   binary (this, GameType* ret, char* name, int priority, handler, GameType* left,
//           GameType* right, leftName, rightName, ...)
// The last parameter of each is the category string ("Default", "General", ...).
// GameType globals come from static initializers:
//   typeInfo(info*, char* name, ...)          registers a base type
//   single(GameType* out, info*)              out = {info}
//   union(GameType* a, GameType* out, GameType* b)   out = a | b, returns out
//
// This script walks every function that calls one of those, simulating register and
// outgoing-stack-slot contents linearly, and prints a CSV.
//
// Script args: <out.csv> [ctor RVAs as key=rva ...]
//   defaults are for build 2.22.154089; override e.g. unary=0x2bf0f0 after an update.
// @category arma-re
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.Reference;

import java.io.PrintWriter;
import java.util.*;

public class CommandTable extends GhidraScript {
    Address base;
    final Map<String, Long> ctor = new LinkedHashMap<>();
    // type expressions: Long = GameType global address, String = base type name,
    // List = union of sub-expressions
    final Map<Long, Object> typeGlobals = new HashMap<>();
    final Map<Long, String> typeInfos = new HashMap<>();

    static final Set<String> VOLATILE = new HashSet<>(Arrays.asList(
            "RAX", "RCX", "RDX", "R8", "R9", "R10", "R11"));

    @Override
    protected void run() throws Exception {
        base = currentProgram.getImageBase();
        ctor.put("nular", 0x2bf790L);
        ctor.put("unary", 0x2bf0f0L);
        ctor.put("binary", 0x2bfc30L);
        ctor.put("typeinfo", 0x2c0280L);
        ctor.put("single", 0x2c0250L);
        ctor.put("union", 0x2c2e70L);
        String[] args = getScriptArgs();
        if (args.length < 1) throw new IllegalArgumentException("usage: CommandTable.java <out.csv> [key=rva ...]");
        for (int i = 1; i < args.length; i++) {
            String[] kv = args[i].split("=");
            ctor.put(kv[0], Long.decode(kv[1]));
        }
        Map<Long, String> byAddr = new HashMap<>();
        for (Map.Entry<String, Long> e : ctor.entrySet()) byAddr.put(base.getOffset() + e.getValue(), e.getKey());

        // Every function that calls a constructor, in address order.
        TreeSet<Long> funcs = new TreeSet<>();
        Map<String, Integer> callSites = new TreeMap<>();
        for (Map.Entry<String, Long> e : ctor.entrySet()) {
            int n = 0;
            for (Reference r : getReferencesTo(base.add(e.getValue()))) {
                if (!r.getReferenceType().isCall()) continue;
                Function f = getFunctionContaining(r.getFromAddress());
                if (f != null) funcs.add(f.getEntryPoint().getOffset());
                n++;
            }
            callSites.put(e.getKey(), n);
        }
        println("call sites per constructor: " + callSites + ", functions: " + funcs.size());

        List<String[]> rows = new ArrayList<>();
        int unresolvedHandlers = 0;
        for (long fa : funcs) {
            Function f = getFunctionAt(toAddr(fa));
            Map<String, Object> reg = new HashMap<>();
            Map<Long, Object> slot = new HashMap<>();
            Map<String, Object> stackTemps = new HashMap<>(); // "rsp+off" -> type expr (union outputs)
            for (Instruction ins : currentProgram.getListing().getInstructions(f.getBody(), true)) {
                String m = ins.getMnemonicString();
                if (m.equals("CALL")) {
                    Address[] flows = ins.getFlows();
                    String kind = flows.length == 1 ? byAddr.get(flows[0].getOffset()) : null;
                    Object ret = null;
                    if (kind != null) {
                        ret = handleCtor(kind, f, ins, reg, slot, stackTemps, rows);
                        if (kind.matches("nular|unary|binary") && rows.get(rows.size() - 1)[2].isEmpty())
                            unresolvedHandlers++;
                    }
                    for (String v : VOLATILE) reg.remove(v);
                    slot.clear();
                    if (ret != null) reg.put("RAX", ret);
                    continue;
                }
                simulate(ins, reg, slot);
            }
        }

        try (PrintWriter w = new PrintWriter(args[0], "UTF-8")) {
            w.println("kind,name,handler_rva,ret,left,right,priority,category,site_rva,regfunc_rva");
            for (String[] r : rows) w.println(String.join(",", r));
        }
        Map<String, Integer> counts = new TreeMap<>();
        Set<String> unique = new HashSet<>();
        for (String[] r : rows) { counts.merge(r[0], 1, Integer::sum); unique.add(r[1].toLowerCase()); }
        println("types: " + typeInfos.size() + " base, " + typeGlobals.size() + " GameType globals");
        println("commands: " + counts + ", unique names: " + unique.size()
                + ", rows without handler: " + unresolvedHandlers);
        println("wrote " + args[0]);
    }

    // --- per-call extraction --------------------------------------------------

    Object handleCtor(String kind, Function f, Instruction call, Map<String, Object> reg,
                      Map<Long, Object> slot, Map<String, Object> stackTemps, List<String[]> rows) {
        switch (kind) {
            case "typeinfo": {
                Object info = reg.get("RCX"), name = reg.get("RDX");
                if (info instanceof Long && name instanceof Long) typeInfos.put((Long) info, cstr((Long) name));
                return null;
            }
            case "single": {
                Object out = reg.get("RCX"), info = reg.get("RDX");
                if (out instanceof Long && info instanceof Long) typeGlobals.put((Long) out, new Object[]{"info", info});
                return out;
            }
            case "union": {
                Object a = typeOperand(reg.get("RCX"), stackTemps), b = typeOperand(reg.get("R8"), stackTemps);
                Object out = reg.get("RDX");
                List<Object> u = Arrays.asList(a, b);
                if (out instanceof Long) typeGlobals.put((Long) out, u);
                else if (out instanceof String) stackTemps.put((String) out, u);
                return out;
            }
        }
        // command constructors
        String name = reg.get("R8") instanceof Long ? cstr((Long) reg.get("R8")) : "";
        Object ret = reg.get("RDX");
        String handler = "", left = "", right = "", prio = "";
        if (kind.equals("nular")) {
            handler = rva(reg.get("R9"));
        } else if (kind.equals("unary")) {
            handler = rva(reg.get("R9"));
            right = typeStr(slot.get(0x20L));
        } else {
            prio = reg.get("R9") instanceof Long ? Long.toString((Long) reg.get("R9")) : "";
            handler = rva(slot.get(0x20L));
            left = typeStr(slot.get(0x28L));
            right = typeStr(slot.get(0x30L));
        }
        // Category is the last string parameter: the highest stack slot holding a
        // non-null pointer.
        String category = "";
        for (long off : new TreeSet<>(slot.keySet()).descendingSet()) {
            Object v = slot.get(off);
            if (v instanceof Long && (Long) v > base.getOffset()) { category = cstr((Long) v); break; }
        }
        rows.add(new String[]{kind, csv(name), handler, csv(typeStr(ret)), csv(left), csv(right), prio,
                csv(category), rva(call.getAddress().getOffset()), rva(f.getEntryPoint().getOffset())});
        return null;
    }

    Object typeOperand(Object v, Map<String, Object> stackTemps) {
        if (v instanceof String && stackTemps.containsKey(v)) return stackTemps.get(v);
        return v;
    }

    // --- instruction simulation ----------------------------------------------

    void simulate(Instruction ins, Map<String, Object> reg, Map<Long, Object> slot) {
        String m = ins.getMnemonicString();
        int nops = ins.getNumOperands();
        Register dst = nops > 0 ? ins.getRegister(0) : null;
        String d = dst == null ? null : dst.getBaseRegister().getName();

        if (m.equals("LEA") && d != null) {
            Object[] src = ins.getOpObjects(1);
            Long abs = absoluteOperand(src);
            if (abs != null) { reg.put(d, abs); return; }
            Long off = rspOffset(src);
            if (off != null) { reg.put(d, "rsp+" + Long.toHexString(off)); return; }
            reg.remove(d);
            return;
        }
        if (m.equals("XOR") && d != null && ins.getRegister(1) != null
                && ins.getRegister(1).getBaseRegister().getName().equals(d)) {
            reg.put(d, 0L);
            return;
        }
        if (m.equals("MOV")) {
            if (d != null) {
                Register s = ins.getRegister(1);
                if (s != null) {
                    Object v = reg.get(s.getBaseRegister().getName());
                    if (v != null) reg.put(d, v); else reg.remove(d);
                    return;
                }
                Object[] src = ins.getOpObjects(1);
                if (src.length == 1 && src[0] instanceof Scalar && ins.getOperandReferences(1).length == 0) {
                    reg.put(d, ((Scalar) src[0]).getValue());
                    return;
                }
                reg.remove(d);
                return;
            }
            // store to [RSP + off]
            Long off = rspOffset(ins.getOpObjects(0));
            if (off != null) {
                Register s = ins.getRegister(1);
                Object v = null;
                if (s != null) v = reg.get(s.getBaseRegister().getName());
                else {
                    Object[] src = ins.getOpObjects(1);
                    if (src.length == 1 && src[0] instanceof Scalar) v = ((Scalar) src[0]).getValue();
                }
                if (v != null) slot.put(off, v); else slot.remove(off);
                return;
            }
        }
        // Anything else: forget registers it writes.
        for (Object o : ins.getResultObjects()) {
            if (o instanceof Register) reg.remove(((Register) o).getBaseRegister().getName());
        }
    }

    Long absoluteOperand(Object[] objs) {
        // RIP-relative [addr] shows up as a single Address or Scalar that is in memory.
        if (objs.length != 1) return null;
        long v;
        if (objs[0] instanceof Address) v = ((Address) objs[0]).getOffset();
        else if (objs[0] instanceof Scalar) v = ((Scalar) objs[0]).getUnsignedValue();
        else return null;
        return currentProgram.getMemory().contains(toAddr(v)) ? v : null;
    }

    Long rspOffset(Object[] objs) {
        boolean rsp = false;
        Long off = null;
        for (Object o : objs) {
            if (o instanceof Register) {
                if (!((Register) o).getName().equals("RSP")) return null;
                rsp = true;
            } else if (o instanceof Scalar) off = ((Scalar) o).getValue();
            else return null;
        }
        if (!rsp) return null;
        return off == null ? 0L : off;
    }

    // --- formatting -------------------------------------------------------------

    String rva(Object v) {
        if (v instanceof Long && (Long) v > base.getOffset()) return "0x" + Long.toHexString((Long) v - base.getOffset());
        return "";
    }

    String typeStr(Object v) {
        TreeSet<String> names = new TreeSet<>();
        if (!collect(v, names, 0)) return v == null ? "" : "?";
        if (names.contains("ANY")) return "ANY";
        return String.join("|", names);
    }

    boolean collect(Object v, Set<String> out, int depth) {
        if (depth > 32) return false;
        if (v == null || v instanceof String) { out.add("?"); return true; } // operand we couldn't track
        if (v instanceof Long) {
            Object def = typeGlobals.get(v);
            if (def == null) { out.add("?" + rva(v)); return true; }
            return collect(def, out, depth + 1);
        }
        if (v instanceof Object[]) {
            String n = typeInfos.get(((Object[]) v)[1]);
            out.add(n == null ? "?info" + rva(((Object[]) v)[1]) : n);
            return true;
        }
        if (v instanceof List) {
            boolean ok = true;
            for (Object o : (List<?>) v) ok &= collect(o, out, depth + 1);
            return ok;
        }
        return false;
    }

    String cstr(long addr) {
        StringBuilder sb = new StringBuilder();
        try {
            for (int i = 0; i < 512; i++) {
                byte b = getByte(toAddr(addr + i));
                if (b == 0) break;
                sb.append((char) (b & 0xff));
            }
        } catch (Exception e) {
            return "";
        }
        return sb.toString();
    }

    static String csv(String s) {
        if (s.contains(",") || s.contains("\"")) return "\"" + s.replace("\"", "\"\"") + "\"";
        return s;
    }
}
