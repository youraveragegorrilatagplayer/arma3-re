// Quick look at addresses given as script args (RVAs):
//   d:<rva>  decompile the function at/containing rva
//   q:<rva>  data at rva: defined value (e.g. string) plus 8 qwords
// Run headless:  -postScript Peek.java d:0x2bf0f0 q:0x1adf9f8
// Output is for reading only; don't commit it.
// @category arma-re
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;

public class Peek extends GhidraScript {
    @Override
    protected void run() throws Exception {
        Address base = currentProgram.getImageBase();
        DecompInterface dec = new DecompInterface();
        dec.openProgram(currentProgram);
        for (String arg : getScriptArgs()) {
            String mode = arg.substring(0, 1);
            Address a = base.add(Long.decode(arg.substring(2)));
            println("==== " + arg + "  (" + a + ")");
            if (mode.equals("w") || mode.equals("s")) {
                // w: write refs; s: any ref from a small function (< 0x100 bytes, e.g. static init)
                for (ghidra.program.model.symbol.Reference r : getReferencesTo(a)) {
                    Function f = getFunctionContaining(r.getFromAddress());
                    if (mode.equals("w") && !r.getReferenceType().isWrite()) continue;
                    if (mode.equals("s") && (f == null || f.getBody().getNumAddresses() >= 0x100)) continue;
                    println("  write from " + r.getFromAddress() + " in " + (f == null ? "?" : f.getEntryPoint()));
                    ghidra.program.model.listing.Instruction ins = getInstructionAt(r.getFromAddress());
                    for (int i = 0; i < 8 && ins != null && ins.getPrevious() != null; i++) ins = ins.getPrevious();
                    for (int i = 0; i < 12 && ins != null; i++, ins = ins.getNext())
                        println("      " + ins.getAddress() + " " + ins);
                }
                continue;
            }
            if (mode.equals("i")) {
                // the 30 instructions leading up to (and including) rva
                ghidra.program.model.listing.Instruction ins = getInstructionContaining(a);
                for (int i = 0; i < 29 && ins != null && ins.getPrevious() != null; i++) ins = ins.getPrevious();
                for (int i = 0; i < 30 && ins != null; i++, ins = ins.getNext())
                    println("      " + ins.getAddress() + " " + ins);
                continue;
            }
            if (mode.equals("d")) {
                Function f = getFunctionContaining(a);
                if (f == null) { println("  no function"); continue; }
                DecompileResults r = dec.decompileFunction(f, 120, monitor);
                println(r.decompileCompleted() ? r.getDecompiledFunction().getC() : "  decompile failed: " + r.getErrorMessage());
            } else {
                Data d = getDataContaining(a);
                if (d != null) println("  data " + d.getDataType().getName() + " = " + d.getDefaultValueRepresentation());
                for (int i = 0; i < 8; i++) {
                    Address q = a.add(i * 8L);
                    println(String.format("  %s  %016x", q, getLong(q)));
                }
            }
        }
        dec.dispose();
    }
}
