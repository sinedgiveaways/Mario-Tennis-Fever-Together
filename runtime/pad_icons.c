// The game's button-prompt pictures for the controller in use (pad_icons.h).
//
// Besides the font's private-use glyphs (ov_font.c), Mario Tennis Fever draws its prompts with small BC4 pictures of the
// Switch's buttons: the face-button diamond with one button lit ("Servir" in a match) and the L and R buttons, 86x86
// texels each. They were found with MTF_DUMP_TEX=small and their raw blocks (the maintainer's dumps of 28/12/2026,
// test-c58774b): each is known by the FNV-1a hash of its blocks once deswizzled. Our own icon for a device is drawn
// with glyph_draw.c and encoded as BC4 (vk_pad_icons.c keeps one image per icon and device, and each draw samples the
// one of its player). Nothing of Nintendo's ships: the Nintendo device keeps the game's own pictures.
#include <string.h>

#include "cfg.h"
#include "glyph_draw.h"
#include "input.h"
#include "input_map.h"
#include "pad_icons.h"

const unsigned char *menu_roboto_ttf(void);   // ui/menu.cpp

enum { ICON_SIZE = 86 };
static const struct { uint64_t hash; int button; } k_icons[] = {
    {0x7c72fc50b33ff1daull, B_A}, {0xdbbdad2eecc1f341ull, B_B}, {0x7b741a03aea26ae4ull, B_X},
    {0xb2926822949dd6a4ull, B_Y}, {0xd35935e55a530e40ull, B_L}, {0x1fecbab87daa4bd9ull, B_R},
};

uint64_t pad_icon_hash(const uint8_t *p, size_t n) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 0x100000001b3ull;
    return h;
}

int pad_icon_match(const uint8_t *blocks, size_t n, int w, int h) {
    if (w != ICON_SIZE || h != ICON_SIZE || n != (size_t)(ICON_SIZE + 3) / 4 * ((ICON_SIZE + 3) / 4) * 8) return -1;
    uint64_t hash = pad_icon_hash(blocks, n);
    for (size_t i = 0; i < sizeof k_icons / sizeof k_icons[0]; i++)
        if (k_icons[i].hash == hash) return (int)i;
    return -1;
}

// MTF_BUTTON_ICONS picks one kind for every player; automatic: each player's own controller (the maintainer,
// 28/12/2026: player 2 with an Xbox controller had player 1's PlayStation icons), player 1's last used one when the
// player has none.
int pad_icon_device_for(int player) {
    const char *v = cfg_value("MTF_BUTTON_ICONS");
    if (!strcmp(v, "nintendo")) return INPUT_DEV_NINTENDO;
    if (!strcmp(v, "xbox")) return INPUT_DEV_XBOX;
    if (!strcmp(v, "playstation")) return INPUT_DEV_PLAYSTATION;
    int d = player > 0 ? input_player_device(player) : -1;
    if (d < 0) d = input_last_device();
    return d == INPUT_DEV_KEYBOARD ? INPUT_DEV_NINTENDO : d;   // the keyboard plays no one: the game's own pictures
}

int pad_icon_device(void) { return pad_icon_device_for(0); }

// The face button of the controller that presses Switch button b: by its label by default (the Xbox pad's A is
// Switch A), by position with MTF_PAD_LAYOUT=positional (the east button is Switch A), as input.c maps them.
int pad_icon_face(int b, int positional) {
    if (!positional) return b;
    return b == B_A ? B_B : b == B_B ? B_A : b == B_X ? B_Y : b == B_Y ? B_X : b;
}

static void draw(GlyphCanvas *c, int dev, int button) {
    static int font_set;
    if (!font_set) glyph_font_set(menu_roboto_ttf()), font_set = 1;
    float s = ICON_SIZE * 0.82f;
    GlyphBox box = {ICON_SIZE * 0.5f, ICON_SIZE * 0.5f, s, s};
    const char *v = cfg_value("MTF_PAD_LAYOUT");
    int face = pad_icon_face(button, v && !strcmp(v, "positional"));
    if (dev == INPUT_DEV_PLAYSTATION) {
        switch (face) {   // the PlayStation pad's positions: south cross (Xbox A), east circle, west square, north triangle
        case B_A: glyph_ps_face(c, box, GLYPH_PS_CROSS); return;
        case B_B: glyph_ps_face(c, box, GLYPH_PS_CIRCLE); return;
        case B_X: glyph_ps_face(c, box, GLYPH_PS_SQUARE); return;
        case B_Y: glyph_ps_face(c, box, GLYPH_PS_TRIANGLE); return;
        case B_L: glyph_tab(c, box, "L1"); return;
        case B_R: glyph_tab(c, box, "R1"); return;
        }
        return;
    }
    switch (face) {   // Xbox
    case B_A: glyph_round(c, box, "A"); return;
    case B_B: glyph_round(c, box, "B"); return;
    case B_X: glyph_round(c, box, "X"); return;
    case B_Y: glyph_round(c, box, "Y"); return;
    case B_L: glyph_tab(c, box, "LB"); return;
    case B_R: glyph_tab(c, box, "RB"); return;
    }
}

// One 4x4 block of 8-bit values as BC4: the block's min and max as the end points, 6 values between.
static void bc4_block(const uint8_t px[16], uint8_t out[8]) {
    uint8_t lo = 255, hi = 0;
    for (int i = 0; i < 16; i++) lo = px[i] < lo ? px[i] : lo, hi = px[i] > hi ? px[i] : hi;
    out[0] = hi, out[1] = lo;
    uint64_t bits = 0;
    if (hi > lo) {
        for (int i = 0; i < 16; i++) {
            int t = (int)((px[i] - lo) * 7 + (hi - lo) / 2) / (hi - lo);   // 0 (lo) .. 7 (hi)
            int idx = t == 7 ? 0 : t == 0 ? 1 : 8 - t;   // palette: 0 = hi, 1 = lo, 2..7 from hi down to lo
            bits |= (uint64_t)idx << (3 * i);
        }
    }
    for (int i = 0; i < 6; i++) out[2 + i] = (uint8_t)(bits >> (8 * i));
}

int pad_icon_bc4(int icon, int dev, uint8_t *blocks, size_t n) {
    if (icon < 0 || icon >= (int)(sizeof k_icons / sizeof k_icons[0]) || dev == INPUT_DEV_NINTENDO) return 0;
    const int bw = (ICON_SIZE + 3) / 4;
    if (n != (size_t)bw * bw * 8) return 0;
    static GlyphCanvas c;
    memset(&c, 0, sizeof c);
    c.size = ICON_SIZE;
    draw(&c, dev, k_icons[icon].button);
    for (int by = 0; by < bw; by++)
        for (int bx = 0; bx < bw; bx++) {
            uint8_t px[16];
            for (int y = 0; y < 4; y++)
                for (int x = 0; x < 4; x++) {
                    int X = bx * 4 + x, Y = by * 4 + y;
                    float v = X < ICON_SIZE && Y < ICON_SIZE ? c.body[Y * ICON_SIZE + X] * (1 - c.mark[Y * ICON_SIZE + X]) : 0;
                    px[y * 4 + x] = (uint8_t)(v <= 0 ? 0 : v >= 1 ? 255 : v * 255.f + .5f);
                }
            bc4_block(px, blocks + ((size_t)by * bw + bx) * 8);
        }
    return 1;
}
