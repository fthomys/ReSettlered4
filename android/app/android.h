#pragma once
#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stddef.h>

extern char android_lib_dir[1024];
void android_init(void);
void android_pick(bool installer, const char *stage);
void android_selected(const char *path, const char *error);
/* the data folder: docs/android.md */
bool android_data_access(void);
void android_ask_access(void);
void android_access_done(bool granted);
void android_pick_data(void);
void android_data_picked(const char *path, const char *error);
void android_default_data_folder(char *out, size_t n);
bool android_data_folder(char *dir, size_t n);
bool android_keep_data_folder(const char *dir);
bool android_holds_data(const char *dir);
bool android_folder_free(const char *dir);
bool android_move_data(const char *from, const char *to, SDL_AtomicInt *done, SDL_AtomicInt *total, char *error,
                       size_t n);
bool android_move_log(const char *dir);
bool android_fetch(const char *url, const char *dest, const char *accept, char *error, size_t n);
bool android_run(const char *const *args, void (*progress)(const char *), char *error, size_t n);
/* the share of the window's height the screen keyboard covers, 0 when it is closed
 * (Android 11 and later) */
float android_keyboard_cover(void);
/* a camera cutout's strips at the window's edges, in its pixels (Android 11 and later) */
void android_cutout(int *left, int *top, int *right, int *bottom);
/* a touch held this long is a right click; on the speed button, F12 */
#define HOLD_MS 450
void android_cancel_touch(void);
void android_touch(SDL_Window *window, const SDL_TouchFingerEvent *f, int w, int h);
/* the speed button (hud.c): drawn in window pixels left of and below right, top, the frame's top
 * right corner, for a speed of 0 or more; a finger it takes reaches neither the game nor touch.c */
void android_hud_draw(SDL_Window *w, SDL_Renderer *r, int speed, float right, float top);
bool android_hud_touch(const SDL_TouchFingerEvent *f);
void android_hud_cancel(void);
/* before another page attaches ui.c to the game's window */
void android_hud_detach(void);
