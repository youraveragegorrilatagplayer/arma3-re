// Name SQF command handlers (and the registration machinery) in the Ghidra project,
// from the CSV that CommandTable.java writes.
//
//   sqf_n_<name>                      nular handler
//   sqf_u_<name>__<ARG>               unary handler
//   sqf_b_<name>__<LEFT>__<RIGHT>     binary handler
//   sqf_<k>_<name>                    one handler serving several overloads of a command
//   sqf_shared_<name1>_<name2>...     one handler serving different commands
//   sqf_register_<category>_<rva>     registration functions
// Operator characters are spelled out (+ plus, == eqeq, >> gtgt...). Each handler also
// gets a plate comment listing every signature it serves.
//
// Only renames functions with a default name (FUN_...) or one this script set before
// (sqf_ prefix), so hand-made names survive reruns. Needs a writable run
// (run_ghidra_script.ps1 -Write).
//
// Script args: <commands.csv> [nular=rva unary=rva binary=rva typeinfo=rva single=rva union=rva]
// @category arma-re
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;

import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.*;

public class ApplyCommandNames extends GhidraScript {
    Address base;
    final Map<String, Integer> stats = new TreeMap<>();

    @Override
    protected void run() throws Exception {
        base = currentProgram.getImageBase();
        String[] args = getScriptArgs();
        if (args.length < 1) throw new IllegalArgumentException("usage: ApplyCommandNames.java <commands.csv> [key=rva ...]");
        Map<String, Long> ctor = new LinkedHashMap<>();
        ctor.put("nular", 0x2bf790L);
        ctor.put("unary", 0x2bf0f0L);
        ctor.put("binary", 0x2bfc30L);
        ctor.put("typeinfo", 0x2c0280L);
        ctor.put("single", 0x2c0250L);
        ctor.put("union", 0x2c2e70L);
        for (int i = 1; i < args.length; i++) {
            String[] kv = args[i].split("=");
            ctor.put(kv[0], Long.decode(kv[1]));
        }

        List<String> lines = Files.readAllLines(Paths.get(args[0]), StandardCharsets.UTF_8);
        String[] header = parse(lines.get(0));
        Map<String, Integer> col = new HashMap<>();
        for (int i = 0; i < header.length; i++) col.put(header[i], i);

        // handler rva -> rows; regfunc rva -> categories
        Map<Long, List<String[]>> byHandler = new LinkedHashMap<>();
        Map<Long, Map<String, Integer>> regCats = new TreeMap<>();
        for (String line : lines.subList(1, lines.size())) {
            if (line.isEmpty()) continue;
            String[] r = parse(line);
            String h = r[col.get("handler_rva")];
            if (!h.isEmpty()) byHandler.computeIfAbsent(Long.decode(h), k -> new ArrayList<>()).add(r);
            regCats.computeIfAbsent(Long.decode(r[col.get("regfunc_rva")]), k -> new TreeMap<>())
                    .merge(r[col.get("category")], 1, Integer::sum);
        }

        for (Map.Entry<Long, List<String[]>> e : byHandler.entrySet()) {
            List<String[]> rows = e.getValue();
            StringBuilder plate = new StringBuilder("SQF command handler");
            Set<String> names = new LinkedHashSet<>();
            Set<String> kinds = new LinkedHashSet<>();
            for (String[] r : rows) {
                names.add(r[col.get("name")]);
                kinds.add(r[col.get("kind")]);
                plate.append("\n  ").append(signature(r, col));
            }
            String name;
            if (rows.size() == 1) {
                String[] r = rows.get(0);
                String k = r[col.get("kind")];
                name = "sqf_" + k.charAt(0) + "_" + clean(r[col.get("name")]);
                if (k.equals("unary")) name += "__" + cleanType(r[col.get("right")]);
                if (k.equals("binary")) name += "__" + cleanType(r[col.get("left")]) + "__" + cleanType(r[col.get("right")]);
            } else if (names.size() == 1 && kinds.size() == 1) {
                name = "sqf_" + kinds.iterator().next().charAt(0) + "_" + clean(names.iterator().next());
            } else {
                StringBuilder sb = new StringBuilder("sqf_shared");
                int n = 0;
                for (String s : names) { if (n++ == 4) { sb.append("_etc"); break; } sb.append("_").append(clean(s)); }
                name = sb.toString();
            }
            apply(e.getKey(), name, plate.toString(), "handler");
        }

        for (Map.Entry<Long, Map<String, Integer>> e : regCats.entrySet()) {
            String cat = Collections.max(e.getValue().entrySet(), Map.Entry.comparingByValue()).getKey();
            int count = e.getValue().values().stream().mapToInt(Integer::intValue).sum();
            apply(e.getKey(), "sqf_register_" + clean(cat.isEmpty() ? "unknown" : cat) + "_" + Long.toHexString(e.getKey()),
                    "Registers " + count + " SQF commands (categories: " + e.getValue() + ")", "regfunc");
        }

        for (Map.Entry<String, Long> e : ctor.entrySet()) {
            String k = e.getKey();
            String n = k.matches("nular|unary|binary") ? "sqf_ctor_" + k : "sqf_type_" + k;
            apply(e.getValue(), n, "SQF registration: " + k + " constructor (see notes/build-*.md)", "ctor");
        }
        println("result: " + stats);
    }

    void apply(long rva, String name, String plate, String what) throws Exception {
        Address a = base.add(rva);
        Function f = getFunctionAt(a);
        if (f == null) {
            Function containing = getFunctionContaining(a);
            if (containing != null) {
                println("  skip " + name + ": 0x" + Long.toHexString(rva) + " is inside " + containing.getName());
                stats.merge(what + " inside other function", 1, Integer::sum);
                return;
            }
            disassemble(a);
            f = createFunction(a, null);
            if (f == null) {
                println("  skip " + name + ": could not create function at 0x" + Long.toHexString(rva));
                stats.merge(what + " no function", 1, Integer::sum);
                return;
            }
            stats.merge(what + " function created", 1, Integer::sum);
        }
        String cur = f.getName();
        boolean ours = cur.startsWith("sqf_");
        if (f.getSymbol().getSource() != SourceType.DEFAULT && !ours) {
            println("  keep " + cur + " at 0x" + Long.toHexString(rva) + " (wanted " + name + ")");
            stats.merge(what + " kept existing name", 1, Integer::sum);
            return;
        }
        if (!cur.equals(name)) {
            try {
                f.setName(name, SourceType.USER_DEFINED);
            } catch (ghidra.util.exception.DuplicateNameException ex) {
                f.setName(name + "_" + Long.toHexString(rva), SourceType.USER_DEFINED);
            }
        }
        f.setComment(plate);
        stats.merge(what + (ours ? " renamed (rerun)" : " renamed"), 1, Integer::sum);
    }

    String signature(String[] r, Map<String, Integer> col) {
        String k = r[col.get("kind")], n = r[col.get("name")], ret = r[col.get("ret")];
        String cat = " [" + r[col.get("category")] + "]";
        if (k.equals("nular")) return n + " -> " + ret + cat;
        if (k.equals("unary")) return n + " " + r[col.get("right")] + " -> " + ret + cat;
        return r[col.get("left")] + " " + n + " " + r[col.get("right")] + " -> " + ret
                + " (priority " + r[col.get("priority")] + ")" + cat;
    }

    static String cleanType(String t) {
        if (t.isEmpty()) return "NONE";
        return t.replace("|", "_").replace("?", "X");
    }

    static String clean(String s) {
        StringBuilder sb = new StringBuilder();
        for (char c : s.toCharArray()) {
            if (Character.isLetterOrDigit(c) || c == '_') { sb.append(c); continue; }
            switch (c) {
                case '+': sb.append("plus"); break;
                case '-': sb.append("minus"); break;
                case '*': sb.append("mul"); break;
                case '/': sb.append("div"); break;
                case '%': sb.append("mod"); break;
                case '^': sb.append("pow"); break;
                case '!': sb.append("not"); break;
                case '=': sb.append("eq"); break;
                case '<': sb.append("lt"); break;
                case '>': sb.append("gt"); break;
                case '&': sb.append("and"); break;
                case '|': sb.append("or"); break;
                case '#': sb.append("hash"); break;
                case ':': sb.append("colon"); break;
                case ' ': sb.append("_"); break;
                default: sb.append(String.format("x%02x", (int) c));
            }
        }
        return sb.toString();
    }

    // Minimal CSV line parser (handles quoted fields with "" escapes).
    static String[] parse(String line) {
        List<String> out = new ArrayList<>();
        StringBuilder cur = new StringBuilder();
        boolean q = false;
        for (int i = 0; i < line.length(); i++) {
            char c = line.charAt(i);
            if (q) {
                if (c == '"' && i + 1 < line.length() && line.charAt(i + 1) == '"') { cur.append('"'); i++; }
                else if (c == '"') q = false;
                else cur.append(c);
            } else if (c == '"') q = true;
            else if (c == ',') { out.add(cur.toString()); cur.setLength(0); }
            else cur.append(c);
        }
        out.add(cur.toString());
        return out.toArray(new String[0]);
    }
}
