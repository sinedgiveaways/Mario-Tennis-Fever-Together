# runtime/stream

Online play in a browser: F1 > Multiplayer > **Online play in a browser** streams the game's picture and sound to
friends' browsers (Chrome, Edge or Firefox: WebCodecs) through a Cloudflare quick tunnel, and each friend's gamepads
or touch controls are the first players without a controller (players 2 to 4, up to three browsers). A browser's
keyboard plays no one (the maintainer, 27/12/2026). The host needs nothing set up: the first start downloads
`cloudflared` (pinned 2026.11.2, SHA-256 checked) next to the program. Guide: [docs/browser-play.md](../../docs/browser-play.md).

From MKW Together (sinedgiveaways/mkw-remote-together 6d11f17, `runtime/stream/`, MIT, the maintainer's own code), in
place of MTF Recomp's own stream (`stream_host.c`, `stream_webrtc.cpp`, `stream_hwenc.cpp`, removed on 27/12/2026),
which MKW Together's came from through Orbitals Together. Its tests: `tests/stream/run.py`.

| File | What it is |
|---|---|
| `stream.h` | The interface (`webplay_*`): start, stop, state and link for the menu; the hand-over of frames (`gfx_present.c`) and samples (`audio_mixer.c`) |
| `stream_win.c` | HTTP and WebSocket server on 127.0.0.1, `cloudflared` and its `trycloudflare.com` address, one H.264 or VP8 encoder per browser and one Opus encoder, the page the friend opens and its gamepads as players (`input_remote_pad`, `input.h`) |
| `h264_mf_win.c`, `h264_mf_win.h` | H.264 from the GPU's own encoder (NVENC, AMF, Quick Sync) through Media Foundation, `mfplat.dll` loaded at run time (Windows N editions have none: VP8) |
| `h264_annexb.c`, `h264_annexb.h` | The picture as NV12 for that encoder (BT.601 limited range) and WebCodecs' codec string from an access unit's SPS |
| `stream_scale.c`, `stream_scale.h` | The picture made smaller for one browser (bilinear) and the level a browser that fell behind steps down to |
| `stream_rate.c`, `stream_rate.h` | The rate against the link (a browser's resting round trip, late or calm, the rate for the next second) and the capture cadence |

How it flows: Start copies the link once Cloudflare has registered the tunnel, and a notice shows it; the link is the
room's secret and is never logged. The friend opens it: the page connects back over a WebSocket and gets the first
free player. While a browser is connected, each present also copies the picture at the chosen size
(`gfx_present.c`); each browser's encoder takes it at its own rate and size, and steps down by itself when that
browser falls behind. The sound is the SDL device's (5.1 folded to stereo, `audio_mixer.c`).
