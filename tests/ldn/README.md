# tests/ldn

Jeu en local between two PCs (`runtime/ldn.c`, phase 2 of the plan, 27/12/2026). `harness.c` includes `ldn.c`,
built for Linux, and hands it the control packets of a host on another PC (a socket on 127.0.0.2). It checks that a
station reaches the host where its packets come from (the host lists itself at 127.0.0.1), that a game packet to
10.114.0.1 reaches that PC and its answer reads as from 10.114.0.1, that a host of another version is not listed, and that GetNetworkInfo before any network answers nn::ldn's
invalid state (0x40cb), the only Result Jeu en local goes on with. A network created after a scan is on the control port
(`MTF_LDN_PORT`, which `run.py` sets to a free port). A RecvFrom with Horizon's MSG_DONTWAIT (0x80) that finds
nothing comes back at once with EAGAIN (11: nn::socket uses Linux errno
values, the ones the game understands). The NetworkInfo of a created network holds the node count
and the advertise data at the offsets the game reads (0x66, 0x26a). During internet play the sockets talk to the helper (`runtime/inet.h`): a
socket on loopback stands for it.
Run with `python tests/ldn/run.py` (`CC` to choose the compiler); the CI's Checks run it.

| File | What it is |
|---|---|
| `harness.c` | `ldn.c` with stubs for the runtime, and the cases |
| `run.py` | Builds the harness with `ui_text.c` and runs it |
