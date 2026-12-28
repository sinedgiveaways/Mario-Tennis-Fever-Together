# internet

Internet play: Jeu en local (`runtime/ldn.c`) between friends' PCs over the internet, up to 4 PCs (the host and 3
friends). Each friend's PC talks to the host's by a direct WebRTC data channel. The players find each other in a public
list over Nostr's public relays: the host creates a game in F1 > Multiplayer > Jeu en local over the internet, with a password or none,
the others find it with **Find a game** and join, with its password when it asks one (the maintainer, 27/12/2026: no
codes to send each other). A public STUN server (`stun.l.google.com`) only tells each PC its own public address: no
game data goes through it, there is no relay and no server of ours. The list holds no address; the players see each
other's address once connected. The friends are joined to the host only: the host's helper routes a datagram between
two friends and the broadcasts (a scan of Jeu en local).

The game starts the helper (`runtime/inet_win.c`) with the Node.js of the zip (`internet/runtime/node.exe`, fetched by
`tools/nodelib.py` with `node-datachannel` and `@noble/curves` in `internet/node_modules/`), and Jeu en local's sockets
talk to it on loopback while a session runs. Taken from MKW Together's Internet LAN (sinedgiveaways/mkw-remote-together
@ 6d11f17b, the maintainer's, MIT; here GPL-3.0-or-later): `docs/research.md`. Tests: `tests/internet/`.

| File | What it is |
|---|---|
| `lan_peer.cjs` | The helper: `node lan_peer.cjs host\|guest`, commands on stdin (`game`, `name`, `password`, `public on\|off`, `browse`, `pick`, `kick`, `block`; the code lines stay, unused by the menu), `MKI ...` lines on stdout for the game. From MKW Together's, with 4 PCs and the app `mtf-lan` |
| `lan_route.cjs` | The virtual LAN 10.77.0.0/24 (host 10.77.0.1, friends 10.77.0.2 to 10.77.0.4), the host's routing and both frame layouts (data channel; game to helper, the same as `runtime/inet.h`). From MKW Together's |
| `lan_lobby.cjs` | Public games on Nostr's public relays, as MKW Together and Orbitals Together list theirs. **Shared** (`tools/common/sync.py`: edit it in the library); its app here `mtf-lan`, so neither MKW Together nor Orbitals Together lists these games |
