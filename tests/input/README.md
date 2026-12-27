# tests/input

Which player each gamepad is (`runtime/input_order.c`), the maintainer's rule of 27/12/2026: player 1 is the host's
first gamepad, then the friends in the order they came (Steam Remote Play guests' gamepads, browsers), then the host's
other gamepads; past four players the host's other gamepads play no one first. Run with `python tests/input/run.py`
(`CC` to choose the compiler); the CI's Checks run it.

| File | What it is |
|---|---|
| `run.py` | Builds `input_order.c` with a driver that plays steps (a gamepad or a browser comes or goes) and checks the players after them |
