# tools/shaders

Extraction of the game's shaders and their translation to SPIR-V, run by the installer.

| File | What it is |
|---|---|
| `__init__.py` | Makes tools/shaders/ a Python package |
| `cra.py` | Reading the game's shader archives (from nxnative, unmodified, MIT) |
| `extract.py` | Extract every shader of MTF 1.1.1 into build/generated/shaders/src |
| `int_inputs.py` | Find the vertex inputs that are only used as integers and write them as translation answers ({location: uint}) |
| `translate.py` | Translate the extracted shaders (tools/shaders/extract.py) to SPIR-V with the Ampere translator |
