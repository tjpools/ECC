// ExportDecomp.java -- Ghidra headless script: dump decompiled C for the
// ECC core so you can compare it with the hand-written assembly.
//
// Usage (via make ghidra):
//   analyzeHeadless <proj_dir> ECC -import ecc_demo \
//       -postScript ExportDecomp.java <out.c> -scriptPath .
// @category ECC

import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;

import java.io.PrintWriter;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

public class ExportDecomp extends GhidraScript {

    private static final Set<String> TARGETS = new HashSet<>(Arrays.asList(
            "mod_reduce", "mod_add", "mod_sub", "mod_mul", "mod_inverse",
            "add", "mul", "neg", "on_curve"));

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String outPath = args.length > 0 ? args[0] : "decomp.c";

        DecompInterface decomp = new DecompInterface();
        decomp.openProgram(currentProgram);

        List<String> found = new ArrayList<>();
        try (PrintWriter out = new PrintWriter(outPath)) {
            out.printf("// Ghidra decompilation of %s%n%n", currentProgram.getName());
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
                if (!TARGETS.contains(f.getName())) {
                    continue;
                }
                DecompileResults res = decomp.decompileFunction(f, 60, monitor);
                if (res.decompileCompleted()) {
                    out.printf("// --- %s @ %s ---%n", f.getName(), f.getEntryPoint());
                    out.print(res.getDecompiledFunction().getC());
                    out.println();
                    found.add(f.getName());
                }
            }
        } finally {
            decomp.dispose();
        }
        println("ExportDecomp: wrote " + found.size() + " functions: " + found);
    }
}
