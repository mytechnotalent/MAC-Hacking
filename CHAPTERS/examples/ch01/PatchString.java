import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;

/**
 * PatchString.java - Chapter 1 companion script.
 *
 * Run this from Ghidra's Script Manager (Window -> Script Manager) while the
 * `hello` program is open, then export the program as "Original File".
 *
 * It replaces "World!" at 0x1000010aa with "Cora!\0", turning the program's
 * "Hello World!" string into "Hello Cora!".
 */
public class PatchString extends GhidraScript {
    @Override
    public void run() throws Exception {
        Address addr = toAddr(0x1000010aaL);
        byte[] patch = new byte[] { 'C', 'o', 'r', 'a', '!', 0 };
        setBytes(addr, patch);
        println("Patched " + patch.length + " bytes at " + addr);
    }
}
