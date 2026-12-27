# Online play in a browser

Friends play local multiplayer from their own browser: the game's picture and sound go to them through a Cloudflare
link, and their gamepad or touch controls become players 2, 3 and 4. They need neither the game nor Steam: Chrome, Edge
or Firefox is enough, on a PC, a tablet or a phone. ([Version française](browser-play.fr.md).)

It comes from MKW Together, where friends have played this way (24 and 25/12/2026).

## Play

1. F1 > Multiplayer > Online play in a browser > **Start and copy the link**. The first time, the game downloads
   `cloudflared` (55 MB, Cloudflare's program for the link) next to `Mtf-together.exe`.
2. Once the link is ready (a few seconds), it is in your clipboard and shown at the top of the picture. Send it to your
   friends. Whoever has the link can take a free player: send it to your friends only. It is never written to the log.
3. Your friends open it and press a button on their gamepad: each browser is the next free player (a notice says so).
   A second or third gamepad on the same browser gets a player of its own at its first button.
4. Choose local multiplayer in the game. When the game asks for more players than there are controllers, a question
   offers local players, Steam Remote Play Together or **A friend in a browser**, which starts the link as step 1 does.

**Stop** ends the link: your friends are disconnected.

- **Free play and Special games**: on the character select, raise the number of players with RB, then press Start
  (Menu on an Xbox controller) for the question; or start the link before you enter them.
- **The order of the players**: player 1 is your first controller; then your friends, in the order they came (Steam
  or a browser); then your other controllers. With two controllers of your own, a friend by Steam and a friend in a
  browser: your first controller, the Steam friend, the browser friend, your second controller. Past four players your
  other controllers play no one until a place is free again.

A friend's keyboard plays no one (the maintainer's choice, 27/12/2026): each friend needs a gamepad, or the touch
controls on a phone or a tablet.

## Quality

F1 > Multiplayer, under the buttons: **Resolution** (480p to 1080p, 720p by default), **Bit rate** (2 to 12 Mb/s, 4.5
by default), **Frames per second** (30 or 60) and **Video** (Automatic: the graphics card's H.264 when the friend's
browser decodes it, else VP8 on the processor). Each friend gets this at most: when a friend's link is slower, their
picture steps down by itself (first to 30 frames a second, then one resolution lower), without changing the others'.
Three friends need three times your upload.

## What the log says

In `logs/mtf-together-<date>.log`:

- `stream: link ready (the address is not logged: it is the room's secret)`;
- `stream: a browser joined as player 2`, then every 10 s `stream: player 2: ...` (its size, codec, rate, round trip);
- when it cannot work: `stream: ...` with the reason, also shown at the top of the picture.

## Not known yet

Not yet tried with Mario Tennis Fever: the code is MKW Together's, which works there.
