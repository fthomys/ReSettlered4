/* Scrolling with the right button (docs/game-notes.md, Scrolling): drag_scroll lets dragging
 * scroll with border scrolling on, drag_board makes the button grab the map as in ReSettlered II. */
#include "addr.h"
#include "patchlist.h"

/* the pointer at the last move while grabbing, in client pixels */
static int last_x, last_y;

static bool grabbing(void) { return patch_on(P_DRAG_BOARD); }

MOD_HOOK(HOOK_DRAG_SCROLL_TEST)
{
    return patch_on(P_DRAG_SCROLL) ? DRAG_SCROLL_ALLOWED : 0;
}

/* scroll mode is set just before; the distance moved below the game's
 * 4-pixel threshold counts too, from the press point on */
MOD_HOOK(HOOK_DRAG_START)
{
    if (!grabbing())
        return 0;
    last_x = (int)RD(EBX + DRAG_PRESS_X);
    last_y = (int)RD(EBX + DRAG_PRESS_Y);
    return DRAG_DONE;
}

MOD_HOOK(HOOK_DRAG_MOVE)
{
    if (!grabbing())
        return 0;
    int x = (int)ECX, y = (int)ESI;
    /* the camera moves against the pointer, so the map goes with it */
    EDI = (uint32_t)(last_x - x);
    WD(EBP + 8, (uint32_t)(last_y - y));
    last_x = x;
    last_y = y;
    return DRAG_MOVE_CAMERA;
}

MOD_HOOK(HOOK_DRAG_RECENTER)
{
    return grabbing() ? DRAG_DONE : 0;
}

MOD_HOOK(HOOK_DRAG_RELEASE)
{
    return grabbing() ? DRAG_DONE : 0;
}

#ifndef __ANDROID__
/* Pending 2D pan from trackpad two-finger swipe (runtime/video.c), applied right
 * before RenderFrame so it stays responsive even while the simulation is paused. */
void scroll_apply_pan(void)
{
    int dx = 0, dy = 0;
    if (!video_take_pan(&dx, &dy))
        return;
    uint32_t h = RD(MAP_HANDLER);
    if (!h || !RD(GFX_OBJECT) || RB(h + MAP_WHEEL_LOCKED) ||
        RB(h + MAP_DRAG_SCROLLING) || RB(h + MAP_DRAG_ZOOM))
        return;
    WD(h + MAP_CAMERA_X, (uint32_t)((int32_t)RD(h + MAP_CAMERA_X) + dx));
    WD(h + MAP_CAMERA_Y, (uint32_t)((int32_t)RD(h + MAP_CAMERA_Y) + dy));
    uint32_t eax = EAX, ecx = ECX, edx = EDX, lr = cpu.last_ret;
    ECX = h;
    guest_call(FN_MAP_UPDATE_CAMERA);
    EAX = eax;
    ECX = ecx;
    EDX = edx;
    cpu.last_ret = lr;
}
#endif

MOD("drag_board", 0);
