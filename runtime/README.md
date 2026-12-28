# runtime

The host runtime: it replaces the console under the lifted game code (Horizon kernel and services, NVN on Vulkan, audio, input, the F1 menu, the browser stream). From MTF Recomp `abdf720` (docs/research.md).

| File | What it is |
|---|---|
| `achievements.c` | RecompLauncher achievements: tells the launcher's session (RL_SESSION) about unlocks |
| `achievements.h` | The achievements' interface (achievements.c) |
| `amiibo.c` | Amiibo dump loader and Horizon OS NFP state emulation |
| `amiibo.h` | Amiibo loader and state management subsystem (540-byte NTAG215 binary dumps) |
| `audio_effects.c` | Delay, standard reverb and compressor DSP of the audio renderer's effects; samples are normalized floats |
| `audio_effects.h` | The audio renderer's delay, reverb and compressor effects: wire layouts and state |
| `audio_mixer.c` | The audio renderer's mixing stage (voice decode and resampling, splitters, mixes, effects, sinks) and the IAudioDevice service, with SDL3 audio output |
| `audio_reverb.c` | The 3D reverb network of the audio renderer's effects (state, command, delay lines, decay delays); samples are normalized floats |
| `audio_reverb.h` | The 3D reverb effect's parameters and state (audio_reverb.c) |
| `audren.c` | audren:u, the audio renderer service: RequestUpdate from the SDK's nn::audio client |
| `audren.h` | audren:u, the audio renderer service: RequestUpdate wire formats, the server-side renderer state, and the mixer interface (audio_mixer.c: the real mixer with SDL3 output) |
| `boot.c` | The boot driver |
| `cfg.c` | Settings: MTF_* environment variables, with mtf.ini next to mtf-recomp.exe behind them |
| `cfg.h` | Settings: the MTF_* environment variables, with mtf.ini next to mtf-recomp.exe behind them (cfg.c) |
| `cpu.h` | Guest CPU state and helpers used by recompiled code |
| `diag_watch.c` | MTF_WATCH=<addr>[+<len>] (hex guest address, len in bytes: default 8, at most 32): which code writes a block of guest memory, and when, against the commands that read it; MTF_WATCH_GLOBALS=1: the game's settings globals that change, at each present |
| `diag_watch.h` | MTF_WATCH: which code writes a block of guest memory, and when, against the commands that read it (diag_watch.c) |
| `dispatch.c` | Indirect-branch dispatch: guest address -> lifted function, O(1) |
| `dispatch.h` | Guest address -> host function lookup for indirect branches (rt_dispatch, declared in cpu.h) |
| `flight.h` | MTF_FLIGHT=1 flight recorder (flight.c) |
| `fs.h` | The nn::fs host layer: the read-only RomFS (romfs.c) and writable save, temporary and cache storage under the profile directory (fs_host.c) |
| `fs_host.c` | nn::fs host implementation of the functions main imports |
| `game_abi.h` | ABI contract between mtf-recomp.exe (runtime) and mtf-game.dll (lifted game code + modules.c) |
| `game_host.c` | Binds lifted game metadata from mtf-game.dll (split Windows build) or statically linked modules.c |
| `gfx.h` | Interface of the graphics layer: window, shader service, back ends and the NVN front end |
| `gfx_null.c` | The null graphics back end: no GPU |
| `gfx_present.c` | Vulkan surface and swapchain, present blit, 60 Hz vsync thread, focus: the window-system-free half of the window (the other half: gfx_window_win.c, through gfx_wsys.h) |
| `gfx_shader.c` | Shaders: the game's NVN2 shaders, translated ahead of time to SPIR-V (tools/shaders/translate.py), and the runtime's own (gfx_shader_own) |
| `gfx_stubs.c` | Hooks of presentation extras this port does not have (HDR output, per-object motion vectors, contact shadows, GPU crumbs, the profiler) and small shared pieces of … |
| `gfx_window_win.c` | The Win32 back end of the window (gfx_wsys.h) |
| `gfx_wsys.h` | Between gfx_present.c (swapchain, present, vsync) and the window system's back end (gfx_window_win.c with Win32, gfx_window_sdl.c with SDL) |
| `glyph_draw.c` | Drawing the button icons (glyph_draw.h) |
| `glyph_draw.h` | Drawing the button icons (ui/glyphs/glyph_draw.c), for the game's glyph sheet (ui/glyphs/glyphs.c) and our own menus |
| `host.h` | Interface of the host runtime: guest memory, modules, kernel, IPC, file system and boot |
| `hostfn.c` | Host functions at synthetic guest addresses |
| `input.c` | Host input: SDL3 gamepads (buttons, sticks, gyro and accelerometer, rumble), one per player; the keyboard plays no one, it only drives the in-game menu |
| `input.h` | Host input for the game's controller (input.c) |
| `input_order.c` | Which player each gamepad is (input_order.h): the host's first, then the friends (Steam guests, browsers) in the order they came, then the host's other gamepads |
| `input_order.h` | Which player each gamepad is (input_order.c), apart from SDL so tests/input builds it |
| `input_map.c` | Binding tables (keyboard/mouse and gamepad), their totk.ini overrides, the pure mapping functions and the Buttons tab's edits (input_map.h) |
| `input_map.h` | Keyboard, mouse and gamepad bindings, free of any window system: the tables map platform-neutral key and pad ids to Switch actions |
| `input_win.h` | The Win32 window's input seams: gfx_window_win.c's window procedure calls these first |
| `ipc.c` | In-process Horizon IPC: SVCs 0x15, 0x1F, 0x21, 0x22, the sm: service manager and the service table |
| `ipc.h` | In-process Horizon IPC: HIPC messages with CMIF or TIPC payloads, answered in place in the caller's message buffer |
| `kernel.c` | Threads, synchronization, virtual cores and fibers of the Horizon kernel |
| `kernel.h` | Kernel internals shared by kernel.c, svc.c and the kernel probe (kernel_probe.c) |
| `inet.c`, `inet.h` | Internet play's session: the helper's lines (`internet/lan_peer.cjs`), the public list, the players, names and passwords, the notices; Jeu en local's sockets ask it for the helper's loopback port. From MKW Together's `ov_inet.c` |
| `inet_win.c` | The helper's process on Windows: `internet\\runtime\\node.exe internet\\lan_peer.cjs`, in a job that ends it with the game, its errors in `logs/inet.log`; this player's key in `inet/identity.key` (DPAPI). From MKW Together's `ov_inet_win.c` |
| `ldn.c` | Clean-room Horizon OS nn::ldn (Link Play) & nn::socket UDP HLE over Winsock2 / POSIX sockets |
| `ldn.h` | Clean-room Horizon OS nn::ldn (Link Play) & nn::socket UDP HLE over Winsock2 |
| `loader.c` | NSO loading at the fixed layout bases, dynamic linking with host overrides, the nnMain identity check, sealing, and --probe-loader |
| `log_redact.c` | Links taken out of a log line (log_redact.h): a notice's link (the browser stream's) never reaches the log |
| `log_redact.h` | Links taken out of a log line (log_redact.c) |
| `main.c` | mtf-recomp.exe entry: reserves the guest address space, parses the command line and runs one mode |
| `memory.c` | Guest address space and the memory SVCs |
| `motion_fusion.c` | Six-axis sensor states (nn::hid::SixAxisSensorState) from gyro and accelerometer samples |
| `mtf.ico` | The program's icon, made from the maintainer's logo (`ui/launcher/images/logo.png`): 16 to 256 pixels, uncompressed |
| `mtf.manifest` | The Windows manifest of mtf-recomp.exe (mtf.rc) |
| `mtf.rc` | mtf-recomp.exe's resources: its icon (mtf.ico, drawn by tools/make_icon.py; gfx_window_win.c gives it to the window) |
| `nfp.c` | Horizon OS nfp:user IPC service implementation (nn::nfp::detail::IUserManager & IUser) |
| `nfp.h` | Nintendo Figurine Platform (nfp:user) Horizon OS IPC service emulation |
| `nvn.h` | NVN type definitions (h1k421, MIT, in the file) |
| `nvn2_ctl.h` | NVN shader control sections, NVN1 (Switch) and NVN2 (Switch 2) |
| `nvn2_ext.c` | NVN2 (Switch 2) procs beyond the NVN1 core |
| `nvn_api.h` | Internal header of the NVN front end, shared by nvn_api_core.c and the other slices (textures, samplers, programs, windows, state objects, command buffers) |
| `nvn_api_cmd.c` | NVN front end, command-buffer slice |
| `nvn_api_core.c` | NVN front end, first slice: device, queue, memory pool, buffer, sync and event objects |
| `nvn_api_obj.c` | NVN front end, second slice: descriptor pools, textures, samplers, programs, windows with present pacing, and the state objects |
| `nvn_ext.c` | NVN entry points beyond the core implementation that only report stored object state, attach debugging metadata, convert timestamps or take hardware hints |
| `nvn_hmap.h` | Open-addressing hash table from fixed-length byte keys -> pointers (linear probing + backward shift on deletion, no tombstones) |
| `nvn_obj.h` | NVN host-side object layout and command record format: written by the NVN front end (nvn_api_*.c, nvn_ext.c), read by the replay (the back ends of gfx.h) |
| `nvn_pool_index.h` | Memory-pool lookup by guest address for the NVN front end (adapted, see THIRD_PARTY_NOTICES.md) |
| `nvn_procs.c` | The NVN proc table: every name the game's proc loader asks for gets a host function |
| `nvn_procs.inc` | The NVN proc names nvnDeviceGetProcAddress answers, one NVN_PROC per name |
| `nvn_tex.c` | NVN texture storage size / alignment / per-level offsets (Tegra X1 block-linear layout) |
| `nvn_tex.h` | NVN texture storage layout (Tegra X1 block-linear), see nvn_tex.c |
| `ov.h` | Shared by the system overrides: runtime/ov_system.c, ov_input.c, ov_media.c and ov_gfx.c, and their probe |
| `ov_audio.c` | nn::audio on the Switch 2 SDK: the audio renderer runs in the game's own process |
| `ov_audioout.c` | nn::audio::AudioOut and the audio device queries, on SDL3 |
| `ov_codec.c` | nn::codec video decoders (the Switch 2 SDK) on the host: VP8 and VP9 through libvpx |
| `pad_icons.c` | The game's button-prompt pictures (the face-button diamond, L and R): which textures they are, and our icon for a controller, drawn and encoded as BC4 (pad_icons.h) |
| `pad_icons.h` | The game's button-prompt pictures for the controller in use (pad_icons.c) |
| `ov_font.c` | Font engine work memory and dynamic Switch/Xbox/PlayStation/Keyboard button icons (nn::fontll::ScalableFontEngine) |
| `ov_gfx.c` | Graphics bring-up: the nn::vi display, layers and the NVN device the game opens |
| `ov_hid.c` | nn::hid for MTF: controller state, six-axis sensor, vibration and the controller applets, answered from the host input (input.c) as one player's controller |
| `ov_net.c` | Network and system-applet services the host does not run, answered as an offline console would |
| `ov_offline.c` | Online services this port does not provide, answered as a console that is offline: nn::friends (friend list, presence, invitations, play history, online play sessions) |
| `ov_resolution.c` | The game's resolution: its output (window textures and HUD) and its 3D scene |
| `ov_switch2.c` | SDK functions of the Switch 2 (SDK 20, "Ounce") beyond the Switch 1 SDK's |
| `ov_system.c` | System service overrides: nn::oe, applet, am, prepo, nfp, err, aoc, pctl, diag, account, time and pl, and the six observers |
| `players.c`, `players.h` | The players of one install (the start screen's Profiles page, from Orbitals Together): the first is `profile/`, the others `profile/players/<n>/`, each its own account, nickname (`nickname.txt`) and save; mtf.ini's `PLAYER` names the one played |
| `perfmon.c` | Performance overlay numbers (runtime/perfmon.h) |
| `perfmon.h` | Performance overlay numbers (runtime/perfmon.c) |
| `platform/` | The OS layer of the runtime: threads, time, locks, files. |
| `ro.c` | nn::ro, loading NRO modules at run time |
| `romfs.c` | The game's read-only RomFS, served from the extracted RomFS directory (tools/nup_extract.py writes the files of the update's RomFS as they are |
| `romfs_path.h` | RomFS path validation (romfs.c, fs_host.c) |
| `sha256.c` | SHA-256 (FIPS 180-4), with the x86 SHA extensions when the CPU has them |
| `sha256.h` | SHA-256 (FIPS 180-4), streaming |
| `shaders/` | GLSL sources of the runtime's own shaders (present, upscalers, HDR, ASTC decode) |
| `simd.h` | Portable C lowering of AArch64 FP / AdvSIMD / crypto / CRC32 (tools/simd_c.py emits calls with constant fields; everything is always_inline so the size/lane/op … |
| `simd_fp.h` | FP helpers for one precision; included twice by simd.h (F = s/float, d/double) |
| `spirv_nan_guard.c` | NaN kept out of the colour targets (gfx_spirv.c gfx_spirv_final, DKB_NAN_GUARD) |
| `spirv_nan_guard.h` | A copy of fragment module w (n words) whose stores to float colour outputs replace each NaN component with marker[component] (spirv_nan_guard.c) |
| `steam_flat.h` | The part of Steam's flat C API steam_rpt.c calls, declared from the Steamworks SDK 1.65 headers so the build needs no SDK; `steam_api64.dll` is loaded at run time from the program's folder |
| `steam_rpt.c` | Steam Remote Play Together (steam_rpt.h): starts Steam's API as the App ID before the game boots (main.c), then the `steam` thread: guests joining and leaving (their keyboards play no one), the menu's invite list and guest link; opens the invite list when the controller applet lacks players (ov_hid.c). From MKW Together |
| `steam_rpt.h` | Steam Remote Play Together (steam_rpt.c): off unless `steam_appid` is set in mtf.ini; set-up in docs/remote-play.md |
| `stream/` | Online play in a browser: the picture and sound to friends' browsers through a Cloudflare link, their gamepads as players 2 to 4 (from MKW Together) |
| `stubs.c` | Host subsystems that are not ported yet |
| `svc.c` | The SVC entry of the lifted code |
| `tex.h` | CPU-side texture code: block-linear <-> linear copies, ASTC decode, NVN format -> VkFormat |
| `tex_astc.c` | ASTC LDR decode on the CPU (adapted from LAS Recomp, see THIRD_PARTY_NOTICES.md) |
| `tex_astc_mt.c` | astc_decode_ldr_mt: astc_decode_ldr with the block rows of one image spread over a persistent worker pool |
| `tex_deswizzle.c` | Block-linear <-> linear copies (Tegra X1 and Switch 2 GOB orders) |
| `third_party/` | Third-party code, kept as upstream: Dear ImGui 1.91.9 (`imgui/`, MIT) |
| `ui/` | The in-game F1 menu on Dear ImGui. |
| `ui_text.c` | The menu catalog (ui_text.h) |
| `ui_text.h` | The menu catalog (runtime/ui_text.c): the text of the in-game menu and its overlay, keyed by stable ids, in English and French |
| `vk.h` | Vulkan-internal header of the graphics layer |
| `vk_astc.c` | ASTC textures on the GPU |
| `vk_backend.c` | The Vulkan graphics back end: gfx_vulkan_backend wires the memory and texture layer (vk_memory.c, vk_texture.c), submission and fences (vk_sync.c) and the present |
| `vk_caps.c` | What the runtime branches on, logged once at device creation, and the fallbacks for GPUs that lack a feature |
| `vk_color.c` | Colour adjustment on the present (vk_color.h) |
| `vk_device.c` | Vulkan instance, physical device choice, logical device, VMA, timeline semaphore and the validation messenger |
| `vk_dlaa.c` | DLAA: NVIDIA DLSS at the scene's own size (MTF_DLAA, mtf.ini DLAA = 1; the menu's Graphics tab) |
| `vk_dlaa.h` | DLAA (vk_dlaa.c): NVIDIA DLSS at the scene's own size, behind MTF_DLAA (mtf.ini dlaa = 1) |
| `vk_dump.c` | MTF_DUMP=<frame> (or "key" |
| `vk_exec.c` | The op-stream replay core of the Vulkan back end |
| `vk_exec.h` | The op-stream replay of the Vulkan back end |
| `vk_exec_draw.c` | Draws, binds and dispatches of the Vulkan op-stream replay: the strong vk_exec_op_draw behind vk_exec.c's weak hook |
| `vk_exec_xfer.c` | Transfers of the Vulkan op-stream replay: buffer and texture copies, texture clears, event signals, counter reports and conditional rendering |
| `vk_formats.c` | NVN format -> VkFormat for the textures of the graphics layer |
| `vk_fsr.c` | AMD FidelityFX Super Resolution 1 on the present path (gfx_present.c present_image) |
| `vk_pad_icons.c` | The game's button-prompt pictures per player: our Xbox and PlayStation icons as images, swapped in at each draw for the player whose screen it is on (pad_icons.h) |
| `vk_guest_cap.c` | GameShare: each guest's own picture read back for that guest's browser (stream/stream.h) |
| `vk_hdr.c` | HDR output (MTF_HDR=1, read at start): an HDR10 swapchain (Rec |
| `vk_headroom.c` | VRAM headroom: the next VMA block of a memory type is allocated on a background thread, not on the render thread |
| `vk_memory.c` | Vulkan memory of the graphics layer |
| `vk_mvobj_fs.h` | Generated by tools/make_mvobj_fs.py: the per-object motion fragment shader (vk_mvobj.c) |
| `vk_pipeline.c` | Graphics and compute pipelines and descriptor layouts of the Vulkan replay |
| `vk_rec.c` | The recorder thread: see vk_rec.h |
| `vk_rec.h` | The recorder thread (vk_rec.c): the Vulkan calls the replay makes into its command buffers are made by a thread of their own |
| `vk_smaa.c` | SMAA 1x on the present (MTF_SMAA = low\|medium\|high; off by default) |
| `vk_sync.c` | Submission, fences and the completion thread of the Vulkan back end |
| `vk_texture.c` | Vulkan textures of the graphics layer |
| `vk_usnap.c` | Uniform blocks as of the submit call |
| `vk_vma.cpp` | Vulkan Memory Allocator implementation (AMD, MIT; from the MSYS2 package vulkan-memory-allocator, not copied) |
| `*_spv.h` | The compiled SPIR-V of the runtime's own shaders (area_down, astc_decode, bc3_encode, color_grade, dlaa_mask, dlaa_mv, fsr_easu, fsr_rcas, fxaa_off, hdr_compose, hdr_encode, hdr_fullscreen, hdr_ui, mirror_sparse, smaa_blend, smaa_edges_high, smaa_edges_low, smaa_edges_medium, smaa_weights_high, smaa_weights_low, smaa_weights_medium, wb_merge), included by the C that draws with them |
