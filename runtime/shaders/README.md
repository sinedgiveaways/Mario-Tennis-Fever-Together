# runtime/shaders

GLSL sources of the runtime's own shaders (present, upscalers, HDR, ASTC decode). Their compiled SPIR-V is in `runtime/*_spv.h`.

| File | What it is |
|---|---|
| `area_down.comp` | An area filter for a picture larger than the window (runtime/vk_fsr.c): each window pixel averages sixteen bilinear taps spread over the part of the picture it covers |
| `astc_decode.comp` | ASTC LDR 2D decode to RGBA8 on the GPU, one invocation per texel |
| `bc3_encode.comp` | RGBA8 texels to BC3 blocks on the GPU, one invocation per 4x4 block |
| `color_grade.comp` | Colour adjustment on the present (runtime/vk_color.c) |
| `dlaa_mv.comp` | Camera motion vectors for DLAA (vk_dlaa.c mv_pass) |
| `ffx/` | AMD FidelityFX FSR 1 headers, unmodified (MIT, `LICENSE.txt`) |
| `fsr_easu.comp` | AMD FidelityFX Super Resolution 1 edge-adaptive upscale (EASU) of the game's output to the swapchain size (runtime/vk_fsr.c) |
| `fsr_rcas.comp` | AMD FidelityFX Super Resolution 1 robust contrast-adaptive sharpening (RCAS) of the EASU result (runtime/vk_fsr.c) |
| `fxaa_off.frag` | The game's FXAA pass with no anti-aliasing (vk_dlaa.c, MTF_AA off or dlaa) |
| `hdr_compose.comp` | HDR10 picture of the present (runtime/vk_hdr.c vk_hdr_encode), crop rectangle at offset of the window texture |
| `hdr_encode.comp` | HDR10 encode on the present (runtime/vk_hdr.c vk_hdr_encode): the game's picture, crop rectangle at offset, linear Rec |
| `hdr_fullscreen.vert` | One triangle over the whole target, for hdr_ui.frag (runtime/vk_hdr.c vk_hdr_ui_compose) |
| `hdr_ui.frag` | The in-game menu on an HDR10 swapchain (runtime/vk_hdr.c vk_hdr_ui_compose) |
| `mirror_sparse.comp` | Copies disjoint word-aligned ranges of a VRAM mirror, one workgroup per range (vk_memory.c) |
| `smaa/` | SMAA's lookup textures. |
| `wb_merge.comp` | Write-back merge of a VRAM mirror (vk_memory.c, wb_merge_record) |
