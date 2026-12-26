# runtime/ui

The in-game F1 menu on Dear ImGui.

| File | What it is |
|---|---|
| `binds_page.cpp` | The remapping rows of the Controls tab (binds_page.h), adapted from dkb-pc-recomp (MIT) |
| `binds_page.h` | The remapping rows of the Controls tab (ui/binds_page.cpp) |
| `fonts/` | The menu's font. |
| `menu.cpp` | The in-game menu (menu.h): Dear ImGui drawn over the presented picture, opened with Minus+Plus on the controller (input.c input_poll), F1 or Esc (menu_win.cpp) |
| `menu.h` | The in-game menu (ui/menu.cpp, Dear ImGui) and its seams to the platform side |
| `menu_sdl.cpp` | SDL3 adapter of the in-game menu: the window's events to menu events (menu.h), as ui/menu_win.cpp does for Win32 |
| `menu_win.cpp` | Win32 adapter of the in-game menu: window messages to menu events (menu.h) |
| `option_rows.cpp` | Two-pane settings pages (option_rows.h): rows on the left, the selected or hovered row's description on the right |
| `option_rows.h` | Settings pages in two panes (ui/option_rows.cpp): option rows on the left, the selected (controller) or hovered (mouse) row's description on the right |
