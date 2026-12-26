// Mario Tennis Fever Together's settings for the files it shares with MKW Together and Orbitals Together
// (sinedgiveaways/bibliotheque-commune, copied by tools/common/sync.py: launcher_look and launcher_setup are built;
// launcher_lastrun and launcher_players are copied, not built yet). The library's launcher/README.md lists each name.
// Not shared: each project writes its own. The shared launcher_setup.h includes this file, so it declares what this
// project alone has beside it.
#pragma once
#include <stddef.h>

#include <SDL3/SDL.h>

#define COMMON_KEY(name) "MTF_" name   // mtf.ini's settings and the test hooks' environment variables
#define COMMON_LOOK_ROWS_TAIL          // OptLook has no field of its own here
#define common_proc_spawn launcher_process
#define common_proc_read SDL_ReadProcess
#define common_proc_wait SDL_WaitProcess

// SDL_CreateProcess(args, pipe) for the launcher's Python tools, without a console window on Windows
// (launcher_process.cpp, as Orbitals Together's)
SDL_Process *launcher_process(const char *const *args, bool pipe);
