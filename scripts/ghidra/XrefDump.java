// For each RVA given as a script argument, print every reference to it, the function
// the reference sits in, and the instructions around it (or nearby qwords if the
// reference comes from data).
// Run headless:  -postScript XrefDump.java 0x1b07730 0x1aeaaf0 ...
// @category arma-re
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.symbol.Reference;

public class XrefDump extends GhidraScript {
    @Override
    protected void run() throws Exception {
        Address base = currentProgram.getImageBase();
        for (String arg : getScriptArgs()) {
            long rva = Long.decode(arg);
            Address target = base.add(rva);
            String s = getDataAt(target) != null ? String.valueOf(getDataAt(target).getValue()) : "?";
            println("==== RVA " + arg + "  (" + target + ")  \"" + s + "\"");
            Reference[] refs = getReferencesTo(target);
            if (refs.length == 0) println("  no references");
            for (Reference r : refs) {
                Address from = r.getFromAddress();
                Function f = getFunctionContaining(from);
                println(String.format("  ref from %s  type=%s  func=%s", from, r.getReferenceType(),
                        f == null ? "(none)" : f.getName() + "@" + f.getEntryPoint()));
                Instruction at = getInstructionAt(from);
                if (at == null) {
                    for (int i = -4; i < 8; i++) {
                        Address a = from.add(i * 8L);
                        println(String.format("      %s  %016x", a, getLong(a)));
                    }
                    continue;
                }
                Instruction ins = at;
                for (int i = 0; i < 6 && ins.getPrevious() != null; i++) ins = ins.getPrevious();
                for (int i = 0; i < 14 && ins != null; i++, ins = ins.getNext()) {
                    println(String.format("    %s %s %s", ins.getAddress().equals(from) ? ">" : " ",
                            ins.getAddress(), ins));
                }
            }
        }
    }
}
