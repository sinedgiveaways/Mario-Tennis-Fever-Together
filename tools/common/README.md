# tools/common

The files shared with MKW Together and Orbitals Together through the private `sinedgiveaways/bibliotheque-commune`.

| File | What it is |
|---|---|
| `sync.py` | Copies the library's files into this project (`--from ../bibliotheque-commune`) and checks the copies (`--check`, the CI). **Shared**: edit it in the library |
| `common.lock.json` | The library's commit and each copied file's SHA-256, written by `sync.py` |
