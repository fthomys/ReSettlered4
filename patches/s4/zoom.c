/* wheel_zoom: the game's own wheel zoom (docs/game-notes.md, Window) in fixed levels around the
 * pointer, instead of 1.5-pixel steps around its camera point between 14 and 72 pixels. */
#include <math.h>

#include "addr.h"
#include "patchlist.h"

static const int levels[] = {50, 75, 100, 125, 150, 200};
#define NLEVELS (int)(sizeof levels / sizeof levels[0])

static int32_t level_size(int i) { return (int32_t)((int64_t)NORMAL_TRIANGLE * levels[i] / 100); }

static int32_t distance(int32_t a, int32_t b) { return a > b ? a - b : b - a; }

static bool from_wheel(void)
{
    uint32_t ret = RD(ESP);
    return ret == WHEEL_IN_RET || ret == WHEEL_IN_SHIFT_RET || ret == WHEEL_OUT_RET;
}

/* sets the next level's size and camera; the original then applies them with 0 steps */
static void zoom(uint32_t map, int notches)
{
    int32_t old = (int32_t)RD(map + MAP_TRIANGLE);
    int cur = 0;
    for (int i = 1; i < NLEVELS; i++)
        if (distance(level_size(i), old) < distance(level_size(cur), old))
            cur = i;
    /* a size between levels (event 0x1b) counts as the nearest level on the way */
    if ((notches > 0 && level_size(cur) > old) || (notches < 0 && level_size(cur) < old))
        notches -= notches > 0 ? 1 : -1;
    int next = cur + notches;
    next = next < 0 ? 0 : next >= NLEVELS ? NLEVELS - 1 : next;
    int32_t size = level_size(next);
    if (size == old)
        return;

    /* the game keeps the camera point at a third of the width and half the height, counted
     * from the panel's right edge: move it so the map point under the pointer stays there */
    int px, py, w, h;
    window_cursor(&px, &py);
    video_mode_size(&w, &h);
    px -= (int32_t)RD(GFX_LEFT_BORDER);
    double r = (double)size / old;
    double x = (int32_t)RD(map + MAP_CAMERA_X), y = (int32_t)RD(map + MAP_CAMERA_Y);
    WD(map + MAP_CAMERA_X, (uint32_t)(int32_t)floor(x * r + (r - 1) * (px - w / 3) + 0.5));
    WD(map + MAP_CAMERA_Y, (uint32_t)(int32_t)floor(y * r + (r - 1) * (py - h / 2) + 0.5));
    WD(map + MAP_TRIANGLE, (uint32_t)size);
}

MOD_REPLACE(FN_ZOOM_IN)
{
    if (!patch_on(P_WHEEL_ZOOM) || !from_wheel()) {
        MOD_ORIGINAL(FN_ZOOM_IN);
        return;
    }
    zoom(ECX, (int)RD(ESP + 4) / WHEEL_STEPS);
    /* with 0 steps the original clamps the camera to the map, hands both to GfxEngine and
     * tells the scripts */
    WD(ESP + 4, 0);
    MOD_ORIGINAL(FN_ZOOM_IN);
}

MOD_REPLACE(FN_ZOOM_OUT)
{
    if (!patch_on(P_WHEEL_ZOOM) || !from_wheel()) {
        MOD_ORIGINAL(FN_ZOOM_OUT);
        return;
    }
    zoom(ECX, -(int)RD(ESP + 4) / WHEEL_STEPS);
    /* zooming in by 0 steps, since zooming out would raise sizes under 14 pixels */
    WD(ESP + 4, 0);
    MOD_ORIGINAL(FN_ZOOM_IN);
}

MOD("wheel_zoom", NULL);
