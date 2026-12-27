# tests

| Folder | What it is |
|---|---|
| `diff/` | Differential tests of the recompiler against Unicorn |
| `stream/` | The browser stream's parts that run without Windows (`runtime/stream/`) and what its code must never do (`python tests/stream/run.py`) |
| `steam/` | Steam Remote Play Together's runtime side (`runtime/steam_rpt.c`) against a mock of Steam (`python tests/steam/run.py`) |
