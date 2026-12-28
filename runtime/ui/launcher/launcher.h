// The start screen (ui/launcher/launcher.cpp), before the game: its own window, gone again when it returns.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

enum { LAUNCHER_QUIT = 0, LAUNCHER_PLAY = 1 };
int launcher_run(void);   // after cfg_init, before the game's address space; LAUNCHER_PLAY: start the game
int launcher_game_ready(const char *dir);   // the setup left a game to start in dir (mtf-game.dll and shaders/)
// The profile folder the game will use: the Profiles page lists and makes its players (players.h). Before launcher_run.
void launcher_set_profile(const char *profile);

#ifdef __cplusplus
}
#endif
