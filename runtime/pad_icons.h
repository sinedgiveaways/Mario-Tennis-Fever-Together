// The game's button-prompt pictures for the controller in use (pad_icons.c): the face-button diamond and the L and R
// buttons, small BC4 textures known by their blocks, redrawn as Xbox or PlayStation buttons when vk_texture.c uploads
// them. The font's own prompt glyphs are ov_font.c's.
#pragma once
#include <stddef.h>
#include <stdint.h>

uint64_t pad_icon_hash(const uint8_t *p, size_t n);        // FNV-1a
// The icon a texture's level-0 BC4 blocks (deswizzled, n bytes, w x h texels) are, or -1.
int pad_icon_match(const uint8_t *blocks, size_t n, int w, int h);
int pad_icon_device(void);                                  // INPUT_DEV_*: the icons to draw (Nintendo: the game's own)
// Our icon for device dev into blocks (n bytes of BC4); 0 when the game's own stays (Nintendo, or not an icon).
int pad_icon_bc4(int icon, int dev, uint8_t *blocks, size_t n);
// The face button of the controller that presses Switch button b (input_map.h B_*): itself by the labels, its mirror
// by position (MTF_PAD_LAYOUT=positional).
int pad_icon_face(int b, int positional);
