# tests/ldn

Loopback tests for the experimental `nn::ldn` / UDP path in `runtime/ldn.c`. The test starts a host and a station with distinct `127.0.0.1` / `127.0.0.2` addresses, checks a message in each direction and the virtual source addresses, and also covers `ConnectPrivate`, disabled network settings and connection timeout. It never sends to a non-loopback address and does not test two physical PCs or the game itself.

Run with `CC=gcc python tests/ldn/run.py` (or `CC=clang`); the CI's Checks run it with clang. The runner copies the current `runtime/ldn.c` into a temporary directory so the stub host and platform headers can replace the Windows runtime headers, then compiles that exact source with the harness.

| File or folder | What it is |
|---|---|
| `harness.c` | Host/station scenarios, loopback-only socket wrappers and runtime stubs |
| `run.py` | Builds the current `runtime/ldn.c` and runs the test cases |
| `stubs/` | Minimal host declarations used by the host-side build |
