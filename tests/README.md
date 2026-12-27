# tests

| Folder | What it is |
|---|---|
| `diff/` | Differential tests of the recompiler against Unicorn |
| `stream/` | The browser stream's parts that run without Windows (`runtime/stream/`) and what its code must never do (`python tests/stream/run.py`) |
| `input/` | Which player each gamepad is (`runtime/input_order.c`): the host's first, then the friends, then the host's others (`python tests/input/run.py`) |
| `steam/` | Steam Remote Play Together's runtime side (`runtime/steam_rpt.c`) against a mock of Steam (`python tests/steam/run.py`) |
| `ldn/` | Experimental LAN transport (`runtime/ldn.c`) between two loopback endpoints (`python tests/ldn/run.py`) |
