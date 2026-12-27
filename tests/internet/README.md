# tests/internet

Internet play's helper (`internet/lan_peer.cjs`, `lan_lobby.cjs`) end to end on this PC, through a small Nostr relay on
loopback and WebRTC on loopback (no network, no STUN). Run with `python tests/internet/run.py`; it needs Node.js with
node-datachannel 0.33.7 and @noble/curves 1.9.7 (`MTF_TEST_NODE_PATH`: their `node_modules`, as the CI's Checks set
it). The checks and the driver are MKW Together's `tests/internet/test_lan_peer_public.py` (@ 6d11f17b, MIT).

| File | What it is |
|---|---|
| `run.py` | Runs the driver and checks what it saw |
| `driver_public.cjs` | The relay on loopback, the helpers it starts and what they print, as one JSON line |
