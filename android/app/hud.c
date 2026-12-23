/* The speed button (speed_button, patches/s4/speed.c): over the map's top right corner while a
 * map runs, half transparent like ReSettlered II's touch buttons. A tap presses the number pad's
 * key of the next speed, 1, 2, 3 and 1 again; held as long as a right click, F12, a minute of the
 * game at once. The game decides whether a key applies (docs/game-notes.md, Game speed). Drawn
 * with the launcher's kit (ui.c) into a layer of its own, laid over the frame with less alpha. */
#include <stdio.h>

#include <SDL3/SDL.h>

#include "android.h"
#include "launcher.h"
#include "rt.h"
#include "ui.h"

/* design pixels of ui.c, 600 to the window's height: as large on the screen as ReSettlered II's */
#define BTN_H 60.f
#define BTN_MIN_W 126.f
#define BTN_PAD 28.f
#define BTN_TOP 15.f
#define BTN_RIGHT 21.f
#define BTN_ALPHA 0xb0

#define VK_NUMPAD0 0x60
#define VK_F12 0x7b
#define SCAN_F12 0x58
static const int scan_numpad[4] = {0x52, 0x4f, 0x50, 0x51};

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *layer;
static bool attached, shown;
static SDL_FRect at;                    /* the button as last drawn, design pixels */
static int speed_now;
static SDL_FingerID finger;
static bool held;
static Uint64 held_since;

/* ui.c's pointer, for the pressed look; window points as SDL's mouse events have them */
static void as_mouse(SDL_EventType type, float px, float py)
{
    float d = SDL_GetWindowPixelDensity(window);
    d = d > 0 ? d : 1;
    SDL_Event m = {0};
    m.type = type;
    if (type == SDL_EVENT_MOUSE_MOTION) {
        m.motion.x = px / d;
        m.motion.y = py / d;
    } else {
        m.button.button = SDL_BUTTON_LEFT;
        m.button.x = px / d;
        m.button.y = py / d;
    }
    ui_event(&m);
}

void android_hud_cancel(void)
{
    if (held && attached) {
        as_mouse(SDL_EVENT_MOUSE_BUTTON_UP, -1000, -1000);
        as_mouse(SDL_EVENT_MOUSE_MOTION, -1000, -1000);
    }
    held = false;
}

void android_hud_detach(void)
{
    android_hud_cancel();
    if (layer)
        SDL_DestroyTexture(layer);
    layer = NULL;
    if (attached)
        ui_detach();
    attached = shown = false;
}

static void press(int vk, int scancode)
{
    window_key(vk, scancode, false, true, false);
    window_key(vk, scancode, false, false, false);
}

/* a tick lasts 71 ms, 47 at speed 2 and 71 / (speed - 1) above */
static void label(char *out, size_t n, int speed)
{
    char factor[8];
    if (speed == 2)
        snprintf(factor, sizeof factor, "%s", tr_decimal_comma() ? "1,5" : "1.5");
    else
        snprintf(factor, sizeof factor, "%d", speed <= 1 ? speed : speed - 1);
    snprintf(out, n, tr(T_HUD_SPEED), factor);
}

static bool held_long(void) { return held && SDL_GetTicksNS() - held_since >= SDL_MS_TO_NS(HOLD_MS); }

/* as wide as the widest of its labels, so the button keeps its size */
static float button_width(void)
{
    char text[64];
    float w = ui_text_width(FONT_BUTTON, tr(T_HUD_JUMP));
    for (int s = 1; s <= 3; s++) {
        label(text, sizeof text, s);
        w = SDL_max(w, ui_text_width(FONT_BUTTON, text));
    }
    return SDL_max(BTN_MIN_W, w + BTN_PAD);
}

void android_hud_draw(SDL_Window *w, SDL_Renderer *r, int speed, float right, float top)
{
    shown = speed >= 0;
    if (!shown) {
        android_hud_cancel();
        return;
    }
    if (!attached || window != w || renderer != r) {
        android_hud_detach();
        window = w;
        renderer = r;
        if (!ui_attach(w, r)) {
            ui_detach();
            rt_log("speed button: no fonts on the game's renderer");
            shown = false;
            return;
        }
        attached = true;
    }
    speed_now = speed;
    int pw, ph;
    SDL_GetWindowSizeInPixels(window, &pw, &ph);
    if (layer && (layer->w != pw || layer->h != ph)) {
        SDL_DestroyTexture(layer);
        layer = NULL;
    }
    if (!layer) {
        if (!(layer = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, pw, ph)))
            return;
        SDL_SetTextureBlendMode(layer, SDL_BLENDMODE_BLEND);
        SDL_SetTextureAlphaMod(layer, BTN_ALPHA);
    }
    float x1, y0;
    ui_design_point(right, top, &x1, &y0);
    at.w = button_width();
    at.h = BTN_H;
    at.x = x1 - BTN_RIGHT - at.w;
    at.y = y0 + BTN_TOP;
    char text[64];
    if (held_long())
        snprintf(text, sizeof text, "%s", tr(T_HUD_JUMP));
    else
        label(text, sizeof text, speed);
    SDL_Texture *target = SDL_GetRenderTarget(renderer);
    SDL_SetRenderTarget(renderer, layer);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    ui_layer_begin();
    ui_button(at.x, at.y, at.w, at.h, text, BUTTON_BRONZE);
    ui_layer_end();
    SDL_SetRenderTarget(renderer, target);
    SDL_RenderTexture(renderer, layer, NULL, NULL);
}

static bool on_button(float px, float py)
{
    float x, y;
    ui_design_point(px, py, &x, &y);
    return x >= at.x && x < at.x + at.w && y >= at.y && y < at.y + at.h;
}

/* A finger that comes down on the button is the button's until it is lifted; it acts only when
 * lifted on the button. */
bool android_hud_touch(const SDL_TouchFingerEvent *f)
{
    if (!shown || !attached)
        return false;
    int pw, ph;
    SDL_GetWindowSizeInPixels(window, &pw, &ph);
    float px = f->x * (float)pw, py = f->y * (float)ph;
    if (f->type == SDL_EVENT_FINGER_DOWN && !held && on_button(px, py)) {
        finger = f->fingerID;
        held = true;
        held_since = SDL_GetTicksNS();
        as_mouse(SDL_EVENT_MOUSE_MOTION, px, py);
        as_mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, px, py);
        return true;
    }
    if (!held || f->fingerID != finger)
        return false;
    if (f->type == SDL_EVENT_FINGER_MOTION) {
        as_mouse(SDL_EVENT_MOUSE_MOTION, px, py);
        return true;
    }
    if (f->type == SDL_EVENT_FINGER_CANCELED) {
        android_hud_cancel();
        return true;
    }
    if (f->type == SDL_EVENT_FINGER_UP) {
        bool jump = held_long();
        android_hud_cancel();
        if (!on_button(px, py))
            return true;
        if (jump) {
            press(VK_F12, SCAN_F12);
        } else {
            int next = speed_now >= 1 && speed_now < 3 ? speed_now + 1 : 1;
            press(VK_NUMPAD0 + next, scan_numpad[next]);
        }
    }
    return true;
}
