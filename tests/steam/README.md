# tests/steam

Steam Remote Play Together's runtime side, `runtime/steam_rpt.c`, built for the host with a mock of Steam in place of
`steam_api64.dll`: start-up and each way it can fail, the invite list when the game lacks controllers, guests joining
and leaving, a guest's keyboard as a player (not in their first 5 s, not for a guest with a controller), the guest link
(never logged), and Automatic's remembered App ID. Run with `python tests/steam/run.py` (clang 17 or newer, `CC` to
choose another); the CI's Checks run it.

| File | What it is |
|---|---|
| `harness.c` | The mock of Steam's flat API, stubs for the runtime functions steam_rpt.c calls, and the cases |
| `run.py` | Builds the harness with `runtime/steam_rpt.c` and `runtime/ui_text.c` and runs each case in its own process and folder |
