# Steam Remote Play Together

Friends who are not in the room play local multiplayer (up to 4 players): Steam streams the game's picture and sound
to them, and their controller or keyboard becomes player 2, 3 or 4. They need only Steam, the Steam Link app, or a
browser with a guest link, not the game. ([Version française](remote-play.fr.md).)

It is off by default and changes nothing until it is set up. The code comes from MKW Together and Orbitals Together,
where friends have played this way (Orbitals Together, 27/11/2026).

## What you need

- Steam installed, running and signed in on the PC that runs the game.
- A Steam game your account owns that supports Remote Play Together: Steam runs Mario Tennis Fever Together as that
  game, so your friends see its name. RetroArch (App ID `1118310`) is free and works.
- `steam_api64.dll` next to `Mtf-together.exe`: the zip has it. Without it, F1 > Multiplayer says
  `Steam's library is missing`.

## Set up

1. **The App ID.** In the game, F1 > Multiplayer > Steam Remote Play Together > **Steam App ID**: RetroArch (1118310).
   Or in `mtf.ini`: `STEAM_APPID = 1118310`. **Automatic** takes the App ID of the Steam game that started the program
   (step 2), and remembers it for a start from the folder. The App ID applies at the next start of the game.
2. **Start the game from Steam**, as that game (needed for the invite list and your friends' controllers: Steam only
   gives them to a game it started):
   - install RetroArch in Steam;
   - right-click it > Properties > General > Launch options, and enter the path of `Mtf-together.exe` in quotes followed
     by `%command%`, for example `"C:\Games\Mtf-together\Mtf-together.exe" %command%`;
   - press Play on RetroArch. The start screen opens; press Play. Empty the launch options to get RetroArch back.

   A Non-Steam Game shortcut does not work: Steam then runs the program as the shortcut, which has no Remote Play
   Together.

## Play

- F1 > Multiplayer > Steam Remote Play Together: **Invite friends** opens Steam's invite list; **Copy guest link**
  copies a link anyone can open (a browser or Steam Link, no Steam account needed). Whoever has the link can join: send
  it to your friends only. The link is never written to the log.
- When the game asks for more players than there are controllers, Steam's invite list opens by itself, and a notice
  says what to do: once your friends have joined and pressed a button, choose the mode again. `STEAM_INVITE = off` in
  `mtf.ini` stops that.
- A guest's controller becomes the next free player from 2 (a notice says which). Steam may hand it over as a Steam
  virtual gamepad or as its own kind (a DualSense, 27/12/2026): any controller that appears while a guest is connected
  is taken as a guest's. A guest without a controller gets a player
  at the first key they press after 5 seconds, with player 1's keys (WASD, K, J...). Esc, F1, F10 and F11 stay yours.
- Your own controller through Steam Input stays player 1.

## What the log says

In `logs/mtf-together-<date>.log`, in this order:

- `boot: started by Steam's %command%: ... left out`: Steam started the program;
- `steam: running as App ID 1118310; Remote Play Together ready`;
- `steam: <name> joined (session ...)`;
- `input: gamepad 2 "..." (a Remote Play guest's)`, or `input: player 2 on a Remote Play guest's keyboard`;
- when it cannot work: `steam: Remote Play Together is off: <why>`, also shown at the top of the picture.

## Not known yet

Mario Tennis Fever does ask for controllers through the console's controller screen in local multiplayer (the log line
`hid: controller applet wants 2 to 2 players`, 27/12/2026), so the invite list opens when one is missing.

- Tested against a mock of Steam (`tests/steam/`), not yet with a real Steam and friends.
- The start screen starts the game again in a new process: Steam's overlay has to follow it there (it did in MKW
  Together, which does the same).
