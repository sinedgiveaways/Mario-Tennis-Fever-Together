// The start screen, shown before the game: Play, Game files and Quit, the game files' state at the lower left and the
// version at the lower right; the Game files page runs the setup (the player's .nup to a game in this folder) and shows
// its steps. A plain start of mtf-recomp.exe comes here (main.c); Play starts the process again with the launcher
// skipped, so the game claims its address space in a fresh process.
//
// Its own window and SDL_Renderer (Dear ImGui's SDL3 and SDL_Renderer back ends), not the game's Vulkan device: nothing
// of the game runs yet. The look is the start screen's of MKW Together and Orbitals Together (launcher_look.h, shared
// through sinedgiveaways/bibliotheque-commune), and the setup's child process is their shared launcher_setup.cpp over
// tools/prepare/prepare.py. The update (launcher_update.h, tools/prepare/update.py, Orbitals Together's) offers the
// maintainer's test builds at start with the key saved on the Game files page; once installed the program starts again
// and sets up again what changed only (prepare.py without --source). The page layout, the Play button, the menu rows and the step list follow Orbitals Together's
// runtime/ui/launcher/launcher.cpp (sinedgiveaways/Orbitals-Together @ 7bd0cf1, the maintainer's code), itself after
// SavageWindRecomp's runtime/ui/launcher.mm (https://github.com/Revivedx/SavageWindRecomp @ 5173d27, MIT).
//
// Test hook: MTF_LAUNCHER_SHOT=<frame>[:files] saves that frame as MTF_LAUNCHER_SHOT_OUT (a BMP, default launcher.bmp) and
// quits.
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_sdlrenderer3.h"
#include "imgui.h"
#include "ui/launcher/launcher.h"
#include "ui/launcher/launcher_firewall.h"
#include "ui/launcher/launcher_look.h"
#include "ui/launcher/launcher_players.h"
#include "ui/launcher/launcher_setup.h"
#include "ui/launcher/launcher_update.h"

// The logo (images/logo.png) and the main page's picture (images/background.jpg) are built into the program and
// decoded by stb_image (third_party/stb, public domain / MIT)
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#include "third_party/stb/stb_image.h"
#pragma clang diagnostic pop
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc23-extensions"   // #embed in C++
static const unsigned char kLogoPng[] = {
#embed "images/logo.png"
};
static const unsigned char kBackgroundJpg[] = {
#embed "images/background.jpg"
};
#pragma clang diagnostic pop

extern "C" {
#include "cfg.h"
#include "platform/platform.h"
#include "ui_text.h"
void rt_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
extern const char rt_port_version[];
const unsigned char *menu_roboto_ttf(void);   // ui/menu.cpp: Roboto Medium, built into the executable
int menu_roboto_ttf_size(void);
}

enum { PAGE_MAIN, PAGE_FILES, PAGE_PLAYERS };
enum : uint64_t { CHECK_EVERY_MS = 10 * 60 * 1000 };   // the start screen looks for a newer build again

static struct {
    SDL_Window *win;
    SDL_Renderer *ren;
    SDL_Texture *logo;
    SDL_Texture *backdrop;     // images/background.jpg; NULL when it does not decode (the page's flat colour)
    int backdrop_w, backdrop_h;
    ImGuiStyle base_style;
    float scale;
    ImFont *body, *head, *big, *item;
    int page, result, focus_main, picking, tools, relaunch;
    char updated[96];          // the update the previous run installed, for the Game files page's note
    char key[256];             // the test builds key being typed (never kept: saved encrypted, then wiped)
    int key_note;              // the key field's last result: UI_TEXT_COUNT none
    unsigned picked_event;
    char exe_dir[PLAT_PATH_MAX * 3];
    char source[PLAT_PATH_MAX * 3];
    long shot_at;
    int shot_page;
} L = {};

static void exe_dir(char *out, size_t cap) {
    out[0] = 0;
    if (!plat_exe_path(out, cap)) return;
    char *cut = plat_last_sep(out);
    if (cut) *cut = 0;
}

extern "C" int launcher_game_ready(const char *dir) {
    char dll[PLAT_PATH_MAX * 3 + 32], shaders[PLAT_PATH_MAX * 3 + 32];
    snprintf(dll, sizeof dll, "%s/mtf-game.dll", dir);
    snprintf(shaders, sizeof shaders, "%s/shaders", dir);
    return plat_file_exists(dll) && plat_dir_exists(shaders);
}

static bool ready(void) {
    return launcher_game_ready(cfg_game_dir()) && !setup_state().running && update_state().phase != UPDATE_FETCHING;
}

// The game files were set up by another version than this program (mtf-install.json's "release"): after an update by
// hand (the zip extracted over the folder) as after the start screen's own.
static bool setup_from_other_version(void) {
    char path[PLAT_PATH_MAX * 3 + 32];
    snprintf(path, sizeof path, "%s/mtf-install.json", cfg_game_dir());
    uint64_t size = 0;
    char *json = (char *)plat_file_read(path, &size);
    if (!json) return false;
    // only a setup that got the game's files: without its extract step there is no copy to set up again from (the
    // maintainer's first setup failed before it, and every start after the update asked for the game again)
    const char *at = strstr(json, "\"extract\"") ? strstr(json, "\"release\"") : nullptr;
    bool other = false;
    // at + 9 is past "release"; the next quote opens the value. One strchr too many used to land on the value's closing
    // quote and compare the text up to "steps" instead: every start set the game up again and, before 8cc3a2e, skipped
    // the update check (the maintainer's launcher logs, 27/12/2026)
    if (at && (at = strchr(at + 9, '"'))) {
        const char *end = strchr(++at, '"');
        other = end && ((size_t)(end - at) != strlen(rt_port_version) || strncmp(at, rt_port_version, (size_t)(end - at)));
    }
    free(json);
    return other;
}

// A built-in picture as a texture of the window's renderer, its size in w and h; NULL when it does not decode.
static SDL_Texture *image_texture(SDL_Renderer *ren, const unsigned char *data, int size, int *out_w, int *out_h) {
    int w = 0, h = 0, n = 0;
    unsigned char *px = stbi_load_from_memory(data, size, &w, &h, &n, 4);
    if (!px) return nullptr;
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
    SDL_Surface *s = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32, px, w * 4);
    SDL_Texture *t = s ? SDL_CreateTextureFromSurface(ren, s) : nullptr;
    if (t) SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
    SDL_DestroySurface(s);
    stbi_image_free(px);
    return t;
}

// ---- fonts and scale: the interface is laid out at 1080 lines and scaled to the window's height
// Latin-1 (English, French), French's oe ligature and the dashes and quotes, as the in-game menu's (ui/menu.cpp)
static const ImWchar kRanges[] = {0x0020, 0x00FF, 0x0152, 0x0153, 0x2010, 0x2027, 0};

static ImFont *font_at(float px) {
    ImFontConfig fc;
    fc.FontDataOwnedByAtlas = false;
    return ImGui::GetIO().Fonts->AddFontFromMemoryTTF((void *)menu_roboto_ttf(), menu_roboto_ttf_size(), px, &fc,
                                                      kRanges);
}

static void restyle(float scale) {
    if (scale == L.scale) return;
    ImGui::GetStyle() = L.base_style;
    ImGui::GetStyle().ScaleAllSizes(scale);
    ImGuiIO &io = ImGui::GetIO();
    io.Fonts->Clear();
    L.body = font_at(26.0f * scale);   // the first one added is the default
    L.head = font_at(36.0f * scale);
    L.big = font_at(60.0f * scale);
    L.item = font_at(30.0f * scale);
    io.FontDefault = L.body;
    ImGui_ImplSDLRenderer3_DestroyFontsTexture();
    ImGui_ImplSDLRenderer3_CreateFontsTexture();
    L.scale = scale;
}

// ---- the pages' pieces
static ImVec4 col4(ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); }

static ImU32 mix(ImU32 a, ImU32 b, float t) {
    ImVec4 x = col4(a), y = col4(b);
    return ImGui::ColorConvertFloat4ToU32(ImVec4(x.x + (y.x - x.x) * t, x.y + (y.y - x.y) * t, x.z + (y.z - x.z) * t,
                                                 x.w + (y.w - x.w) * t));
}

// 0..1 following on (the cursor over a button) with an exponential ease-out, kept per id in the window's storage;
// during a shot the end value at once
static float eased(ImGuiID id, bool on) {
    float *v = ImGui::GetStateStorage()->GetFloatRef(id, 0);
    float to = on ? 1.0f : 0.0f;
    *v = L.shot_at ? to : *v + (to - *v) * (1 - expf(-16 * ImGui::GetIO().DeltaTime));
    return *v;
}

// The height of a row of the main page's menu and of a page's buttons: 60 at 1080 lines, never under 44 pixels.
static float item_height(void) { return fmaxf(44.0f, 60 * L.scale); }

// The main page's one blue button: a play triangle and the label on the left, in the heading's size.
static bool play_button(const char *label, ImVec2 size, bool enabled) {
    float s = L.scale;
    ImVec2 a = ImGui::GetCursorScreenPos(), b(a.x + size.x, a.y + size.y);
    ImGui::BeginDisabled(!enabled);
    bool hit = ImGui::InvisibleButton("##play", size);
    if (enabled && ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    bool held = ImGui::IsItemActive(), cursor = ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
    float hot = eased(ImGui::GetItemID(), enabled && (ImGui::IsItemHovered() || cursor));
    ImGui::EndDisabled();
    ImDrawList *dl = ImGui::GetWindowDrawList();
    ImU32 fill = !enabled ? LOOK_RAISED : held ? LOOK_ACCENT_DOWN : mix(LOOK_ACCENT, LOOK_ACCENT_HOT, hot);
    ImU32 text = enabled ? IM_COL32(255, 255, 255, 255) : LOOK_OFF;
    dl->AddRectFilled(a, b, fill, 4 * s);
    if (cursor) dl->AddRect(ImVec2(a.x - 4 * s, a.y - 4 * s), ImVec2(b.x + 4 * s, b.y + 4 * s), LOOK_FOCUS, 6 * s, 0, 2 * s);
    float fs = L.head->FontSize, k = fs * 0.32f, gap = 18 * s;
    float x = a.x + 28 * s, cy = (a.y + b.y) * 0.5f;
    dl->AddTriangleFilled(ImVec2(x, cy - k), ImVec2(x + k * 1.6f, cy), ImVec2(x, cy + k), text);
    dl->AddText(L.head, fs, ImVec2(x + k * 1.6f + gap, cy - fs * 0.5f), text, label);
    return hit;
}

// A row of the main page's menu: the label alone at rest; under the mouse or the controller's cursor a band of the
// accent that fades out to the right comes in under it, with a bar at its left edge.
static bool menu_item(const char *label, float width, bool enabled) {
    float s = L.scale, hgt = item_height();
    ImVec2 a = ImGui::GetCursorScreenPos(), b(a.x + width, a.y + hgt);
    ImGui::BeginDisabled(!enabled);
    ImGui::PushID(label);
    bool hit = ImGui::InvisibleButton("##item", ImVec2(width, hgt));
    if (enabled && ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    bool held = ImGui::IsItemActive(), cursor = ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
    float hot = eased(ImGui::GetItemID(), enabled && (ImGui::IsItemHovered() || cursor));
    ImGui::PopID();
    ImGui::EndDisabled();
    ImDrawList *dl = ImGui::GetWindowDrawList();
    if (hot > 0.01f) {
        ImVec4 c = col4(held ? LOOK_ACCENT_DOWN : LOOK_ACCENT);
        ImU32 from = ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, 0.85f * hot)),
              to = ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, 0));
        dl->AddRectFilledMultiColor(a, b, from, to, to, from);
        dl->AddRectFilled(a, ImVec2(a.x + 3 * s, b.y), ImGui::ColorConvertFloat4ToU32(ImVec4(1, 1, 1, hot)));
    }
    float fs = L.item->FontSize;
    dl->AddText(L.item, fs, ImVec2(a.x + 24 * s + 4 * s * hot, (a.y + b.y - fs) * 0.5f),
                enabled ? mix(LOOK_HEADING, LOOK_TEXT, hot) : LOOK_OFF, label);
    return hit;
}

static void state_line(bool ok, const char *text) {
    float lh = ImGui::GetTextLineHeight(), r = lh * 0.24f;
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(p.x + r, p.y + lh * 0.5f), r, ok ? LOOK_OK : LOOK_WARN, 16);
    ImGui::SetCursorScreenPos(ImVec2(p.x + r * 2 + 10 * L.scale, p.y));
    ImGui::TextColored(col4(ok ? LOOK_HEADING : LOOK_WARN), "%s", text);
}

// ---- the update: offered above Play, its download's progress, then the files swapped and the program started again
static void update_row(float bw) {
    UpdateState u = update_state();
    char line[700];
    if (u.phase == UPDATE_OFFER) {
        snprintf(line, sizeof line, menu_text(UI_LAUNCH_UPDATE_OFFER), u.tag);
        ImGui::TextColored(col4(LOOK_OK), "%s", line);
        ImGui::SameLine();
        if (ImGui::Button(menu_text(UI_LAUNCH_UPDATE_GET))) update_fetch_start(L.exe_dir);
    } else if (u.phase == UPDATE_FETCHING) {
        int pct = u.total > 0 ? (int)(u.done * 100 / u.total) : 0;
        snprintf(line, sizeof line, menu_text(UI_LAUNCH_UPDATE_FETCHING), u.tag, pct);
        ImGui::TextColored(col4(LOOK_HEADING), "%s", line);
        ImGui::ProgressBar(u.total > 0 ? (float)u.done / (float)u.total : 0.0f, ImVec2(bw, 8 * L.scale), "");
    } else if (u.phase == UPDATE_FAILED) {
        snprintf(line, sizeof line, menu_text(UI_LAUNCH_UPDATE_FAILED), u.error);
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + bw);
        ImGui::TextColored(col4(LOOK_BAD), "%s", line);
        ImGui::PopTextWrapPos();
    }
}

// The firewall rule of Jeu en local, while it is missing: what it is for and the button that asks Windows for it.
static void firewall_row(float bw) {
    int st = firewall_state();
    if (st == FW_OK || st == FW_UNKNOWN) return;
    char line[300];
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + bw);
    if (st == FW_ASKING) {
        ImGui::TextColored(col4(LOOK_HEADING), "%s", menu_text(UI_LAUNCH_FW_ASKING));
    } else {
        ImGui::TextColored(col4(LOOK_WARN), "%s", menu_text(UI_LAUNCH_FW_MISSING));
        if (st == FW_REFUSED) ImGui::TextColored(col4(LOOK_BAD), "%s", menu_text(UI_LAUNCH_FW_REFUSED));
        if (st == FW_FAILED) {
            snprintf(line, sizeof line, menu_text(UI_LAUNCH_FW_FAILED), firewall_error());
            ImGui::TextColored(col4(LOOK_BAD), "%s", line);
        }
        if (ImGui::Button(menu_text(UI_LAUNCH_FW_ALLOW))) firewall_allow_start();
    }
    ImGui::PopTextWrapPos();
}

// A new check, unless one or a download is under way (one child process at a time: launcher_update.cpp keeps one).
static void check_again(void) {
    int ph = update_state().phase;
    if (ph != UPDATE_CHECKING && ph != UPDATE_FETCHING) update_check_start(L.exe_dir);
}

// The Game files page's test builds: the option, the key and what GitHub said of it.
static void test_builds_section(float act_h) {
    float s = L.scale;
    ImGui::TextDisabled("%s", menu_text(UI_LAUNCH_TEST_TITLE));
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + fminf(ImGui::GetContentRegionAvail().x, 940 * s));
    ImGui::TextUnformatted(menu_text(UI_LAUNCH_TEST_HELP));
    ImGui::PopTextWrapPos();
    bool on = cfg_bool("MTF_UPDATE_TEST") != 0;
    if (ImGui::Checkbox(menu_text(UI_LAUNCH_TEST_ON), &on)) {
        cfg_set("MTF_UPDATE_TEST", on ? "1" : "0");
        cfg_save();
        if (on) check_again();
    }
    if (!on) return;
    bool saved = update_test_key_saved() != 0;
    int st = update_test_key_status();
    UiTextId note = st == TEST_KEY_REFUSED ? UI_LAUNCH_TEST_REFUSED : st == TEST_KEY_OK ? UI_LAUNCH_TEST_OK
                  : saved ? UI_LAUNCH_TEST_SAVED : UI_LAUNCH_TEST_MISSING;
    ImGui::TextColored(col4(st == TEST_KEY_REFUSED || !saved ? LOOK_WARN : LOOK_OK), "%s", menu_text(note));
    ImGui::SetNextItemWidth(fminf(ImGui::GetContentRegionAvail().x, 700 * s));
    ImGui::InputTextWithHint("##key", menu_text(UI_LAUNCH_TEST_KEY), L.key, sizeof L.key, ImGuiInputTextFlags_Password);
    ImGui::BeginDisabled(!L.key[0]);
    if (ImGui::Button(menu_text(UI_LAUNCH_TEST_SAVE), ImVec2(0, act_h))) {
        L.key_note = update_test_key_set(L.key) ? (int)UI_TEXT_COUNT : (int)UI_LAUNCH_TEST_BAD;
        memset(L.key, 0, sizeof L.key);
        if (L.key_note == (int)UI_TEXT_COUNT) check_again();
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(!saved);
    if (ImGui::Button(menu_text(UI_LAUNCH_TEST_FORGET), ImVec2(0, act_h))) update_test_key_forget();
    ImGui::EndDisabled();
    ImGui::SameLine();
    UpdateState u = update_state();
    ImGui::BeginDisabled(u.phase == UPDATE_CHECKING || u.phase == UPDATE_FETCHING || !saved);
    if (ImGui::Button(menu_text(UI_LAUNCH_TEST_CHECK), ImVec2(0, act_h))) check_again();
    ImGui::EndDisabled();
    if (L.key_note != (int)UI_TEXT_COUNT) ImGui::TextColored(col4(LOOK_BAD), "%s", menu_text((UiTextId)L.key_note));
    if (u.phase == UPDATE_IDLE && st == TEST_KEY_OK) ImGui::TextDisabled("%s", menu_text(UI_LAUNCH_TEST_LATEST));
    if (u.phase == UPDATE_OFFER || u.phase == UPDATE_FETCHING || u.phase == UPDATE_FAILED) update_row(ImGui::GetContentRegionAvail().x * 0.5f);
}

// ---- the main page
// Its picture (images/background.jpg, the maintainer's, 28/12/2026) covers the window, scaled to fill it and held at its
// bottom, so that the Remote Play Together band drawn in it stays whole in a wider window (only the sky is cut); a light
// shade on the left under the menu, as Orbitals Together's (launcher_backdrop.cpp). Its top in the window and its height
// in *top and *height.
static constexpr float kBackdropBand = 0.85f;   // where the picture's band starts, as a share of its height
static void backdrop_draw(ImDrawList *dl, float w, float h, float *top, float *height) {
    float k = fmaxf(w / L.backdrop_w, h / L.backdrop_h), sw = L.backdrop_w * k, sh = L.backdrop_h * k;
    float x = (w - sw) * 0.5f, y = h - sh;
    dl->AddImage((ImTextureID)(intptr_t)L.backdrop, ImVec2(x, y), ImVec2(x + sw, y + sh));
    ImU32 dark = IM_COL32(8, 12, 24, 120), none = IM_COL32(8, 12, 24, 0);
    dl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(w * 0.40f, y + sh * kBackdropBand), dark, none, none, dark);
    *top = y, *height = sh;
}

static void page_main(float w, float h) {
    float s = L.scale, left = 96 * s, cw = 440 * s, lh = ImGui::GetTextLineHeight();
    bool ok = ready();
    float items = item_height(), gap = 12 * s, play_h = fmaxf(52.0f, 76 * s);
    float title_h = L.big->FontSize + 4 * s + lh, col_h = title_h + 48 * s + play_h + gap * 2 + items * 3;
    ImGui::SetNextWindowPos(ImVec2(left - 8 * s, fmaxf(32 * s, (h - col_h) * 0.45f) - 8 * s));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8 * s, 8 * s));   // room for the cursor's ring
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, gap));
    ImGui::Begin("##main", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground |
                                        ImGuiWindowFlags_AlwaysAutoResize);
    ImDrawList *dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    const char *title = "Mario Tennis Fever";
    float ts = L.big->FontSize, mark = L.logo ? title_h + 24 * s : 0, mx = mark ? mark + 24 * s : 0;
    if (L.logo)   // the logo on the left of the title, a little taller than its two lines
        dl->AddImage((ImTextureID)(intptr_t)L.logo, ImVec2(p.x, p.y - 12 * s), ImVec2(p.x + mark, p.y - 12 * s + mark));
    dl->AddText(L.big, ts, ImVec2(p.x + mx, p.y - ts * 0.06f), LOOK_TEXT, title);
    dl->AddText(ImVec2(p.x + mx + 4 * s, p.y + ts + 4 * s), LOOK_HEADING, menu_text(UI_LAUNCH_SUBTITLE));
    float title_w = mx + L.big->CalcTextSizeA(ts, FLT_MAX, 0, title).x;
    ImGui::Dummy(ImVec2(fmaxf(cw, title_w), title_h + 48 * s - gap));
    if (L.focus_main) {
        ImGui::SetKeyboardFocusHere();
        L.focus_main = 0;
    }
    update_row(cw);
    firewall_row(cw);
    if (play_button(menu_text(UI_LAUNCH_PLAY), ImVec2(cw, play_h), ok)) L.result = LAUNCHER_PLAY;
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
    ImGui::Dummy(ImVec2(0, gap));
    char profile[160];   // the player the next start plays, as Orbitals Together's main page
    snprintf(profile, sizeof profile, menu_text(UI_LAUNCH_PLAYER), launcher_player_name());
    if (menu_item(profile, cw, true)) L.page = PAGE_PLAYERS;
    if (menu_item(menu_text(UI_LAUNCH_FILES), cw, true)) L.page = PAGE_FILES;
    if (menu_item(menu_text(UI_LAUNCH_QUIT), cw, true)) L.result = LAUNCHER_QUIT;
    ImGui::PopStyleVar();
    ImGui::End();
    ImGui::PopStyleVar(2);

    // the game files at the lower left, the version at the lower right: above the picture's band when it has one
    ImDrawList *fg = ImGui::GetForegroundDrawList();
    float y = h - 48 * s - lh, r = lh * 0.24f, top = 0, height = 0;
    if (L.backdrop) {
        backdrop_draw(ImGui::GetBackgroundDrawList(), w, h, &top, &height);
        y = fminf(y, top + height * kBackdropBand - lh - 20 * s);
    }
    const char *state = menu_text(ok ? UI_LAUNCH_FILES_READY : UI_LAUNCH_FILES_MISSING);
    fg->AddCircleFilled(ImVec2(left + r, y + lh * 0.5f), r, ok ? LOOK_OK : LOOK_WARN, 16);
    fg->AddText(ImVec2(left + r * 2 + 10 * s, y), ok ? LOOK_HEADING : LOOK_WARN, state);
    char ver[96];
    snprintf(ver, sizeof ver, "Mario Tennis Fever Together %s", rt_port_version);
    fg->AddText(ImVec2(w - 56 * s - ImGui::CalcTextSize(ver).x, y), LOOK_DIM, ver);
}

static bool back_pressed(void) {
    return ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false);
}

// ---- the game files page: the player's copy, the setup and its progress
static const UiTextId kStepText[SETUP_STEPS] = {UI_LAUNCH_STEP_CHECK, UI_LAUNCH_STEP_EXEFS, UI_LAUNCH_STEP_ROMFS,
                                                UI_LAUNCH_STEP_GENERATE, UI_LAUNCH_STEP_COMPILE, UI_LAUNCH_STEP_SHADERS,
                                                UI_LAUNCH_STEP_WARM, UI_LAUNCH_STEP_CLEANUP};

static void SDLCALL picked(void *, const char *const *files, int) {
    SDL_Event e = {};
    e.type = L.picked_event;
    e.user.data1 = files && files[0] ? SDL_strdup(files[0]) : nullptr;
    if (!SDL_PushEvent(&e)) SDL_free(e.user.data1);
}

// Why the setup failed, in the menu language: the launcher's own codes have their text; prepare.py's carry its message
// (in English, from installer/text/en.json) as the detail.
static void error_text(const SetupState &st, char *out, size_t cap) {
    char why[600];
    if (!strcmp(st.code, "cancelled")) snprintf(why, sizeof why, "%s", menu_text(UI_SETUP_ERR_CANCELLED));
    else if (!strcmp(st.code, "stopped")) snprintf(why, sizeof why, "%s", menu_text(UI_SETUP_ERR_STOPPED));
    else if (!strcmp(st.code, "no_setup")) snprintf(why, sizeof why, "%s", menu_text(UI_LAUNCH_NO_TOOLS));
    else snprintf(why, sizeof why, menu_text(UI_SETUP_ERR_DETAIL), st.error[0] ? st.error : st.code);
    snprintf(out, cap, menu_text(UI_LAUNCH_SETUP_FAILED), why);
}

// A step's mark: done a green disc with a dark tick, under way a ring with a blue arc going round, to come an empty ring.
static void step_mark(ImDrawList *dl, ImVec2 c, float r, bool done, bool now) {
    float s = L.scale;
    if (done) {
        dl->AddCircleFilled(c, r, LOOK_OK, 28);
        ImVec2 tick[3] = {ImVec2(c.x - r * 0.46f, c.y + r * 0.04f), ImVec2(c.x - r * 0.10f, c.y + r * 0.38f),
                          ImVec2(c.x + r * 0.48f, c.y - r * 0.32f)};
        dl->AddPolyline(tick, 3, LOOK_PANEL, 0, 2.4f * s);
        return;
    }
    dl->AddCircle(c, r - s, LOOK_LINE, 28, 2.2f * s);
    if (!now) return;
    float a = L.shot_at ? 0.6f : (float)ImGui::GetTime() * 5.0f;
    dl->PathArcTo(c, r - s, a, a + 1.9f, 16);
    dl->PathStroke(LOOK_ACCENT, 0, 2.6f * s);
}

// The setup's steps, one per line: its mark, its name and, for the one under way, a bar with the count after it (a band
// going along the bar while the step has no count).
static void setup_progress(const SetupState &st) {
    float s = L.scale, lh = ImGui::GetTextLineHeight(), row = lh + 14 * s, r = lh * 0.48f;
    ImDrawList *dl = ImGui::GetWindowDrawList();
    for (int i = 0; i < SETUP_STEPS; i++) {
        bool now = st.running && st.step == i;
        ImVec2 p = ImGui::GetCursorScreenPos();
        float avail = ImGui::GetContentRegionAvail().x, cy = p.y + row * 0.5f, ty = cy - lh * 0.5f;
        ImGui::Dummy(ImVec2(avail, row - ImGui::GetStyle().ItemSpacing.y));
        step_mark(dl, ImVec2(p.x + r, cy), r, st.done[i] != 0, now);
        const char *name = menu_text(kStepText[i]);
        float x = p.x + r * 2 + 14 * s;
        dl->AddText(ImVec2(x, ty), st.done[i] || now ? LOOK_TEXT : LOOK_DIM, name);
        x += ImGui::CalcTextSize(name).x + 18 * s;
        if (st.done[i] == 2) dl->AddText(ImVec2(x, ty), LOOK_DIM, menu_text(UI_LAUNCH_STEP_KEPT));
        if (!now) continue;
        char count[48] = "";
        if (st.total > 0) snprintf(count, sizeof count, "%ld / %ld", st.progress, st.total);
        float cw = count[0] ? ImGui::CalcTextSize(count).x + 16 * s : 0, right = p.x + avail;
        ImVec2 a(x, cy - 5 * s), b(right - cw, cy + 5 * s);
        if (b.x - a.x < 60 * s) continue;
        dl->AddRectFilled(a, b, LOOK_RAISED, 5 * s);
        if (st.total > 0) {
            float f = fminf(1.0f, fmaxf(0.0f, (float)st.progress / (float)st.total));
            dl->AddRectFilled(a, ImVec2(a.x + fmaxf(10 * s, (b.x - a.x) * f), b.y), LOOK_ACCENT, 5 * s);
            dl->AddText(ImVec2(right - cw + 16 * s, ty), LOOK_HEADING, count);
        } else {
            float span = b.x - a.x, band = span * 0.28f;
            float x0 = a.x + (span + band) * (float)fmod(ImGui::GetTime() * 0.7, 1.0) - band;
            dl->AddRectFilled(ImVec2(fmaxf(a.x, x0), a.y), ImVec2(fminf(b.x, x0 + band), b.y), LOOK_ACCENT, 5 * s);
        }
    }
}

// The setup, with what the start screen decided beside the shared setup_start's arguments, in the environment the
// child inherits (tools/prepare/prepare.py): the language of its error lines and NVIDIA DLSS. source NULL: the last
// setup's copy, kept in game/ (a folder set up already needs no .nup to be set up again). The program's folder runs it,
// the game folder (cfg_game_dir: RecompLauncher's {data}, else the same folder) gets the game.
static void start_setup(const char *source) {
    plat_setenv("MTF_SETUP_LANG", menu_lang());
    plat_setenv("MTF_SETUP_DLSS", cfg_bool("MTF_SETUP_DLSS") ? "1" : "0");
    setup_start(L.exe_dir, cfg_game_dir(), source, source ? 0 : -1);
}

static void accent_push(void) {
    ImGui::PushStyleColor(ImGuiCol_Button, col4(LOOK_ACCENT));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, col4(LOOK_ACCENT_HOT));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, col4(LOOK_ACCENT_DOWN));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, 1));
}

static void page_files(float w, float h) {
    float s = L.scale, ww = fminf(w, 1500 * s), act_h = item_height();
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), ImVec2(w, h), LOOK_PANEL);
    ImGui::SetNextWindowPos(ImVec2(floorf((w - ww) * 0.5f), 0), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(ww, h), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(64 * s, 44 * s));
    ImGui::Begin("##files", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground);
    ImGui::PopStyleVar();
    ImGui::PushFont(L.head);
    ImGui::TextUnformatted(menu_text(UI_LAUNCH_FILES));
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, 4 * s));
    float bottom = item_height() + ImGui::GetStyle().ItemSpacing.y * 2;
    ImGui::BeginChild("##files_body", ImVec2(0, -bottom), ImGuiChildFlags_NavFlattened);
    bool ok = launcher_game_ready(cfg_game_dir());
    SetupState st = setup_state();
    ImGui::BeginDisabled(L.picking != 0);
    state_line(ok, menu_text(ok ? UI_LAUNCH_FILES_READY : UI_LAUNCH_FILES_MISSING));
    if (L.updated[0]) {
        char note[300];
        snprintf(note, sizeof note, menu_text(UI_LAUNCH_UPDATED), L.updated);
        ImGui::TextColored(col4(LOOK_OK), "%s", note);
    }
    // a line of some 75 letters at most: wider, the eye loses its place on the way back
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + fminf(ImGui::GetContentRegionAvail().x, 940 * s));
    ImGui::TextUnformatted(menu_text(UI_LAUNCH_FILES_HELP));
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
    ImGui::TextDisabled("%s", menu_text(UI_LAUNCH_FOLDER));
    ImGui::SameLine();
    ImGui::TextWrapped("%s", cfg_game_dir());
    ImGui::Dummy(ImVec2(0, 8 * s));
    ImGui::Separator();
    ImGui::Dummy(ImVec2(0, 8 * s));
    if (!L.tools) {
        ImGui::TextWrapped("%s", menu_text(UI_LAUNCH_NO_TOOLS));
    } else {
        ImGui::BeginDisabled(st.running != 0);
        ImGui::TextDisabled("%s", menu_text(UI_LAUNCH_SOURCE));
        ImGui::SameLine();
        ImGui::TextWrapped("%s", L.source[0] ? L.source : ok ? menu_text(UI_LAUNCH_SOURCE_LAST) : "-");
        static const SDL_DialogFileFilter kNup[] = {{"Switch 2 package (.nup)", "nup"}};
        if (ImGui::Button(menu_text(UI_LAUNCH_PICK_NUP), ImVec2(0, act_h))) {
            L.picking = 1;
            SDL_ShowOpenFileDialog(picked, nullptr, L.win, kNup, 1, nullptr, false);
        }
        ImGui::SameLine();
        if (ImGui::Button(menu_text(UI_LAUNCH_PICK_FOLDER), ImVec2(0, act_h))) {
            L.picking = 1;
            SDL_ShowOpenFolderDialog(picked, nullptr, L.win, nullptr, false);
        }
        ImGui::Dummy(ImVec2(0, 8 * s));
        bool dlss = cfg_bool("MTF_SETUP_DLSS") != 0;
        if (ImGui::Checkbox(menu_text(UI_LAUNCH_DLSS_ON), &dlss)) {
            cfg_set("MTF_SETUP_DLSS", dlss ? "1" : "0");
            cfg_save();
        }
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + fminf(ImGui::GetContentRegionAvail().x, 940 * s));
        ImGui::TextDisabled("%s", menu_text(UI_LAUNCH_DLSS_HELP));
        ImGui::PopTextWrapPos();
        ImGui::Dummy(ImVec2(0, 8 * s));
        ImGui::BeginDisabled(!L.source[0] && !ok);
        accent_push();   // the page's main action, in the blue
        if (ImGui::Button(menu_text(ok ? UI_LAUNCH_SETUP_AGAIN : UI_LAUNCH_SETUP), ImVec2(0, act_h)))
            start_setup(L.source[0] ? L.source : nullptr);
        ImGui::PopStyleColor(4);
        ImGui::EndDisabled();
        ImGui::EndDisabled();
        if (st.running) {
            ImGui::SameLine();
            if (ImGui::Button(menu_text(UI_LAUNCH_CANCEL), ImVec2(0, act_h))) setup_cancel();
        }
        // the result right under Set up, by the button that started it
        if (st.finished > 0) ImGui::TextColored(col4(LOOK_OK), "%s", menu_text(UI_LAUNCH_SETUP_DONE));
        if (st.finished < 0) {
            char msg[800];
            error_text(st, msg, sizeof msg);
            ImGui::PushTextWrapPos(0);
            ImGui::TextColored(col4(LOOK_BAD), "%s", msg);
            ImGui::PopTextWrapPos();
        }
        if (st.running || st.finished) {
            ImGui::Dummy(ImVec2(0, 12 * s));
            setup_progress(st);
        }
    }
    ImGui::Dummy(ImVec2(0, 8 * s));
    ImGui::Separator();
    ImGui::Dummy(ImVec2(0, 8 * s));
    test_builds_section(act_h);
    ImGui::EndDisabled();
    ImGui::EndChild();
    // Not set up: this page is the start screen and its bottom button quits; set up, it goes back. While the setup runs
    // the button takes no input (one click would throw away minutes of work); Cancel stops it on purpose.
    ImGui::BeginDisabled(st.running || L.picking);
    ImGui::Spacing();
    const ImGuiStyle &sty = ImGui::GetStyle();
    const char *back = menu_text(ok ? UI_LAUNCH_BACK : UI_LAUNCH_QUIT);
    float bw = ImGui::CalcTextSize(back).x + sty.FramePadding.x * 4;
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - sty.WindowPadding.x - bw);
    bool leave = ImGui::Button(back, ImVec2(bw, item_height()));
    ImGui::EndDisabled();
    leave = leave || (!st.running && !L.picking && back_pressed());
    ImGui::End();
    if (!leave) return;
    if (ok) {
        L.page = PAGE_MAIN;
        L.focus_main = 1;
    } else {
        L.result = LAUNCHER_QUIT;
    }
}

// ---- the Profiles page (launcher_players.cpp, shared): the players of this install, the one the next start plays
static void page_players(float w, float h) {
    float s = L.scale, ww = fminf(w, 1500 * s);
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), ImVec2(w, h), LOOK_PANEL);
    ImGui::SetNextWindowPos(ImVec2(floorf((w - ww) * 0.5f), 0), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(ww, h), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(64 * s, 44 * s));
    ImGui::Begin("##players", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                           ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground);
    ImGui::PopStyleVar();
    ImGui::PushFont(L.head);
    ImGui::TextUnformatted(menu_text(UI_LAUNCH_PLAYERS));
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, 4 * s));
    const ImGuiStyle &sty = ImGui::GetStyle();
    launcher_players_page(L.scale, item_height() + sty.ItemSpacing.y * 2);
    ImGui::Spacing();
    const char *back = menu_text(UI_LAUNCH_BACK);
    float bw = ImGui::CalcTextSize(back).x + sty.FramePadding.x * 4;
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - sty.WindowPadding.x - bw);
    bool leave = ImGui::Button(back, ImVec2(bw, item_height()));
    // Esc or B goes back too, but not while a name is typed or the removal's question is open (they take it themselves)
    if (!ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId) && !ImGui::GetIO().WantTextInput && back_pressed())
        leave = true;
    ImGui::End();
    if (leave) {
        L.page = PAGE_MAIN;
        L.focus_main = 1;
    }
}

extern "C" void launcher_set_profile(const char *profile) { launcher_players_set_base(profile); }

// ---- the window
static bool open_window(void) {
    SDL_SetHint(SDL_HINT_APP_ID, "mario-tennis-fever-together");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        rt_log("launcher: SDL_Init failed: %s", SDL_GetError());
        return false;
    }
    float ds = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    if (!(ds > 0)) ds = 1;
    // hidden until its first frame is drawn: shown at once, it is black while the first frame is made
    SDL_WindowFlags f = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN;
    L.win = SDL_CreateWindow("Mario Tennis Fever Together", (int)(1280 * ds), (int)(720 * ds), f);
    L.ren = L.win ? SDL_CreateRenderer(L.win, nullptr) : nullptr;
    if (!L.ren) {
        rt_log("launcher: no window: %s", SDL_GetError());
        return false;
    }
    SDL_SetRenderVSync(L.ren, 1);
    SDL_SetWindowMinimumSize(L.win, (int)(960 * ds), (int)(540 * ds));
    return true;
}

static void save_shot(void) {
    SDL_Surface *s = SDL_RenderReadPixels(L.ren, nullptr);
    const char *out = getenv("MTF_LAUNCHER_SHOT_OUT");
    if (!out || !*out) out = "launcher.bmp";
    bool ok = s && SDL_SaveBMP(s, out);
    rt_log("launcher: shot %s %s", out, ok ? "saved" : SDL_GetError());
    SDL_DestroySurface(s);
}

extern "C" int launcher_run(void) {
    L.result = -1;
    L.focus_main = 1;
    exe_dir(L.exe_dir, sizeof L.exe_dir);
    if (const char *t = getenv("MTF_LAUNCHER_SHOT")) {   // (test) <frame>[:files]
        L.shot_at = atol(t);
        L.shot_page = strstr(t, ":files") ? PAGE_FILES : PAGE_MAIN;
    }
    if (!open_window()) return LAUNCHER_PLAY;   // no start screen: the game itself says what is wrong
    L.picked_event = SDL_RegisterEvents(1);
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    launcher_look_style(L.base_style);
    ImGui_ImplSDL3_InitForSDLRenderer(L.win, L.ren);
    ImGui_ImplSDLRenderer3_Init(L.ren);
    L.logo = image_texture(L.ren, kLogoPng, (int)sizeof kLogoPng, nullptr, nullptr);
    L.backdrop = image_texture(L.ren, kBackgroundJpg, (int)sizeof kBackgroundJpg, &L.backdrop_w, &L.backdrop_h);
    if (!L.backdrop) rt_log("launcher: the background picture did not load: the main page keeps its flat colour");
    L.tools = setup_available(L.exe_dir);
    if (!L.shot_at) firewall_check();
    L.key_note = UI_TEXT_COUNT;
    L.page = L.shot_at ? L.shot_page : launcher_game_ready(cfg_game_dir()) ? PAGE_MAIN : PAGE_FILES;
    int updated = !L.shot_at && update_just_installed(L.exe_dir, L.updated, sizeof L.updated);
    char state[PLAT_PATH_MAX * 3 + 32];
    snprintf(state, sizeof state, "%s/mtf-install.json", cfg_game_dir());
    int other = !updated && !L.shot_at && setup_from_other_version();
    if ((updated || other) && L.tools && plat_file_exists(state)) {
        // set up again what the new version changed, from the last setup's copy (prepare.py without --source)
        rt_log("launcher: %s: setting up again what changed", updated ? "updated" : "the game files are another version's");
        L.page = PAGE_FILES;
        start_setup(nullptr);
    }
    // a newer build is looked for at every start but the one right after an update: a start that set the game up again
    // by itself used to skip it (the maintainer saw no offer after a restart, 26/12/2026); and again every 10 minutes
    // while the start screen is open (CHECK_EVERY_MS), for a build published meanwhile
    if (!L.shot_at && !updated) update_check_start(L.exe_dir);
    uint64_t checked_ms = plat_now_ms();
    rt_log("launcher: start screen in %s, game folder %s, game files %s, setup tools %s", L.exe_dir, cfg_game_dir(),
           launcher_game_ready(cfg_game_dir()) ? "ready" : "not set up", L.tools ? "present" : "missing");
    for (long frame = 1; L.result < 0; frame++) {
        if (!L.shot_at && plat_now_ms() - checked_ms > CHECK_EVERY_MS) {
            checked_ms = plat_now_ms();
            check_again();
        }
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == L.picked_event) {
                L.picking = 0;
                if (e.user.data1) snprintf(L.source, sizeof L.source, "%s", (const char *)e.user.data1);
                SDL_free(e.user.data1);
                continue;
            }
            if (e.type == SDL_EVENT_QUIT && !setup_state().running) L.result = LAUNCHER_QUIT;
            if (e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_F11 && !e.key.repeat)
                SDL_SetWindowFullscreen(L.win, !(SDL_GetWindowFlags(L.win) & SDL_WINDOW_FULLSCREEN));
            if (L.shot_at) continue;
            SDL_ConvertEventToRenderCoordinates(L.ren, &e);   // the interface is laid out in pixels
            ImGui_ImplSDL3_ProcessEvent(&e);
        }
        int pw, ph;
        SDL_GetCurrentRenderOutputSize(L.ren, &pw, &ph);
        restyle(fmaxf(0.5f, (float)ph / 1080.0f));
        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        io.DisplaySize = ImVec2((float)pw, (float)ph);
        io.DisplayFramebufferScale = ImVec2(1, 1);
        ImGui::NewFrame();
        ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), ImVec2((float)pw, (float)ph), LOOK_BG);
        if (L.page == PAGE_MAIN) page_main((float)pw, (float)ph);
        else if (L.page == PAGE_PLAYERS) page_players((float)pw, (float)ph);
        else page_files((float)pw, (float)ph);
        // a downloaded update goes in place whatever the page: started from the Game files page of a folder not set up
        // yet (which has no way back to the main page), it waited in update/ and was never installed (the maintainer,
        // test-48c45d8 to test-6a891e1, 26/12/2026)
        if (update_state().phase == UPDATE_READY && !setup_state().running && update_apply(L.exe_dir)) {
            L.relaunch = 1;   // the new files are in place: start them once this window is gone
            L.result = LAUNCHER_QUIT;
        }
        ImGui::Render();
        SDL_SetRenderDrawColor(L.ren, 0, 0, 0, 255);
        SDL_RenderClear(L.ren);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), L.ren);
        if (L.shot_at && frame == L.shot_at) {
            save_shot();
            L.result = LAUNCHER_QUIT;
        }
        if (frame == 1) SDL_ShowWindow(L.win);
        SDL_RenderPresent(L.ren);
    }
    if (setup_state().running) setup_cancel();
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    if (L.logo) SDL_DestroyTexture(L.logo);
    if (L.backdrop) SDL_DestroyTexture(L.backdrop);
    SDL_DestroyRenderer(L.ren);
    SDL_DestroyWindow(L.win);
    SDL_Quit();
    rt_log("launcher: %s", L.result == LAUNCHER_PLAY ? "play" : L.relaunch ? "the update starts" : "quit");
    if (L.relaunch) update_relaunch(L.exe_dir);
    return L.result;
}
