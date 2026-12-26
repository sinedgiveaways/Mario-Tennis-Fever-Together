# recomp

The recompiler: the game's AArch64 code (NSO and NRO modules) to C, run on the player's PC by the installer. From MTF Recomp `abdf720`.

| File | What it is |
|---|---|
| `flags.py` | Function-local NZCV for recomp/gen.py |
| `gen.py` | The C generator: lifted functions written as C (adapted from LAS Recomp, see THIRD_PARTY_NOTICES.md) |
| `glue.py` | Write the runtime's module glue (modules.c, layout.h) for the lifted modules |
| `jumptables.py` | Static jump-table resolution for computed `br` |
| `layout.py` | Guest address layout of the loaded modules, computed from their sizes |
| `lift.py` | Generate C from selected game NSOs and summarize the emitted coverage |
| `lifter.py` | The AArch64 lifter: instructions to C statements (adapted from LAS Recomp) |
| `module.py` | One loaded NSO module as the generator and its analyses see it: image at a guest base, .text as words |
| `module_scan.py` | Write a metadata-only report for selected NSO modules |
| `nro_capture.py` | Record the title's NRR-registered NRO hashes and verify a locally captured NRO |
| `nro_lift.py` | Verify a captured runtime NRO against its NRR, then lift it as a static module |
| `nso.py` | NSO module reading: header, segments, decompression (adapted from LAS Recomp) |
| `patches.py` | Code patch table for the generator: guest instructions replaced in the lifted C, switchable at run time |
| `regs.py` | Function-local general registers for recomp/gen.py |
| `simd_c.py` | FP/AdvSIMD lowering to portable C (adapted from LAS Recomp) |
