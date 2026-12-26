# tests/diff

Differential tests of the recompiler against Unicorn (an AArch64 reference CPU).

| File | What it is |
|---|---|
| `atomic.py` | Differential test of exclusives and atomics against Unicorn (max CPU model, which has the ARMv8.1 LSE atomics) |
| `common.py` | Shared parts of the differential tests: Unicorn reference, operand generators, build and run of harness.c |
| `func.py` | Differential test of whole emitted functions: recomp/gen.py's C for a guest function against Unicorn running the same function from its entry until it returns |
| `harness.c` | Runs lifted tests and writes the resulting CPU state per case |
| `lift.py` | Differential test of the lifter on the game's own instructions: lifted C against Unicorn, one instruction at a time |
| `simd.py` | Differential test of the portable FP/SIMD lowering (lifter simd='c') against Unicorn as a Cortex-A57 |
