// Warlords II name write-back for tools/export_ghidra_names.py (Ghidra 12.1.2, headless postScript).
//   apply    <table.tsv> <report.tsv>  rename functions, set plate comments and DOS-level prototypes
//   indirect <table.tsv> <report.tsv>  read-only: list computed calls that have no call reference
// Table columns: address, current_name, name, source, prototype, comment (tab-separated, header first).
// @category Warlords
import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.script.GhidraScript;
import ghidra.app.util.parser.FunctionSignatureParser;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.FunctionDefinitionDataType;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.SourceType;
import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

public class ApplyW2Names extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 3) {
            throw new IllegalArgumentException("usage: apply|indirect <table.tsv> <report.tsv>");
        }
        if (args[0].equals("apply")) {
            apply(Path.of(args[1]), Path.of(args[2]));
        } else if (args[0].equals("indirect")) {
            indirect(Path.of(args[2]));
        } else {
            throw new IllegalArgumentException("unknown mode " + args[0]);
        }
    }

    private void apply(Path table, Path report) throws Exception {
        List<String> lines = Files.readAllLines(table, StandardCharsets.UTF_8);
        Map<String, Integer> col = new HashMap<>();
        String[] head = lines.get(0).split("\t", -1);
        for (int i = 0; i < head.length; i++) col.put(head[i], i);
        FunctionSignatureParser parser = new FunctionSignatureParser(currentProgram.getDataTypeManager(), null);
        int renamed = 0, kept = 0, missing = 0, comments = 0, protos = 0, protoFailed = 0;
        try (BufferedWriter out = Files.newBufferedWriter(report, StandardCharsets.UTF_8)) {
            out.write("address\tresult\tdetail\n");
            for (String line : lines.subList(1, lines.size())) {
                String[] f = line.split("\t", -1);
                String at = f[col.get("address")], name = f[col.get("name")];
                String proto = f[col.get("prototype")], comment = f[col.get("comment")];
                Address addr = toAddr(at);
                Function fn = getFunctionAt(addr);
                if (fn == null) {
                    missing++;
                    out.write(at + "\tmissing\tno function at the entry\n");
                    continue;
                }
                if (!name.isEmpty() && !fn.getName().equals(name)) {
                    String old = fn.getName();
                    fn.setName(name, SourceType.USER_DEFINED);
                    renamed++;
                    out.write(at + "\trenamed\t" + old + " -> " + name + "\n");
                } else {
                    kept++;
                }
                if (!comment.isEmpty()) {
                    setPlateComment(addr, comment);
                    comments++;
                }
                if (proto.isEmpty()) continue;
                try {
                    FunctionDefinitionDataType def = parser.parse(fn.getSignature(), proto);
                    def.setName(fn.getName());
                    ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(addr, def, SourceType.USER_DEFINED);
                    if (cmd.applyTo(currentProgram, monitor)) {
                        protos++;
                    } else {
                        protoFailed++;
                        out.write(at + "\tprototype failed\t" + cmd.getStatusMsg() + "\n");
                    }
                } catch (Exception e) {
                    protoFailed++;
                    out.write(at + "\tprototype failed\t" + e.getClass().getSimpleName() + ": " + e.getMessage() + "\n");
                }
            }
        }
        println(String.format("ApplyW2Names: %d renamed, %d kept, %d missing, %d comments, %d prototypes, %d prototypes failed",
                renamed, kept, missing, comments, protos, protoFailed));
    }

    private void indirect(Path report) throws Exception {
        int computed = 0, unresolved = 0;
        try (BufferedWriter out = Files.newBufferedWriter(report, StandardCharsets.UTF_8)) {
            out.write("site\tcaller_entry\tcaller_name\tinstruction\n");
            for (Function fn : currentProgram.getFunctionManager().getFunctions(true)) {
                for (Instruction ins : currentProgram.getListing().getInstructions(fn.getBody(), true)) {
                    if (!ins.getFlowType().isCall() || !ins.getFlowType().isComputed()) continue;
                    computed++;
                    boolean resolved = false;
                    for (Reference ref : ins.getReferencesFrom()) {
                        if (ref.getReferenceType().isCall()) resolved = true;
                    }
                    if (resolved) continue;
                    unresolved++;
                    out.write(ins.getAddress() + "\t" + fn.getEntryPoint() + "\t" + fn.getName() + "\t" + ins + "\n");
                }
            }
        }
        println(String.format("ApplyW2Names indirect: %d computed calls, %d with no call reference", computed, unresolved));
    }
}
