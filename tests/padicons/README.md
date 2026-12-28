# tests/padicons

The game's button-prompt pictures for the controller in use (`runtime/pad_icons.c`), built for the host with
`runtime/glyph_draw.c` and stand-ins for the settings and the input: which textures are prompt pictures, that Xbox and
PlayStation controllers get our icon and Nintendo ones keep the game's, that the BC4 encoding decodes back to the
drawing, and the face button by the labels or by position. Run with `python tests/padicons/run.py` (`CC` to choose the
compiler).

| File | What it is |
|---|---|
| `run.py` | The driver, built and run, and its checks |
