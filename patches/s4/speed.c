/* speed_button (Android): whether a map runs and its speed, for the overlay button in
 * android/app/hud.c, which presses the game's own keys (docs/game-notes.md, Game speed). */
#ifdef __ANDROID__
#include "addr.h"
#include "patchlist.h"

static int speed(void) { return RD(MAP_HANDLER) ? (int)RD(GAME_SPEED) : -1; }

static void init(void) { video_speed_source(speed); }

MOD("speed_button", init);
#endif
