# tests/stream

The browser stream (`runtime/stream/`): its rate against the link and its capture cadence (`stream_rate.c`), the
picture made smaller and the levels a slow browser steps down to (`stream_scale.c`), the H.264 codec string and the NV12
conversion (`h264_annexb.c`), a notice's link replaced in the log (`log_redact.c`), built for the host; and checks of `stream_win.c` and `steam_rpt.c`'s code: the links are
never logged, a refused gamepad is told once, the page sends no keyboard. The expected values are MKW Together's.
Run with `python tests/stream/run.py` (`CC` to choose the compiler); the CI's Checks run it.

| File | What it is |
|---|---|
| `run.py` | The drivers of the three C files, built and run, and the code checks |
