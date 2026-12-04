#pragma once

#include <math.h>
#include "theft4_touch_input.h"

typedef enum {
    Theft4TouchMove,
    Theft4TouchBack,
    Theft4TouchStart,
    Theft4TouchLB,
    Theft4TouchRB,
    Theft4TouchLT,
    Theft4TouchY,
    Theft4TouchX,
    Theft4TouchB,
    Theft4TouchA,
    Theft4TouchRT,
    Theft4TouchUp,
    Theft4TouchDown,
    Theft4TouchLeft,
    Theft4TouchRight,
    Theft4TouchL3,
    Theft4TouchR3,
    Theft4TouchControlCount,
} Theft4TouchControl;

typedef struct { double x, y, width, height; } Theft4TouchRect;
typedef struct {
    Theft4TouchRect controls[Theft4TouchControlCount];
    // Legal origins for the floating stick. Its whole base stays inside the safe area.
    Theft4TouchRect stickOrigins;
    double touchMargin;
} Theft4TouchLayout;

typedef struct {
    double x, y, scale;
    bool positioned;
} Theft4HUDPlacement;

typedef struct {
    Theft4HUDPlacement controls[Theft4TouchControlCount];
    double camera, movement, opacity;
} Theft4HUDProfile;

static inline double theft4_hud_limit(double value, double minimum, double maximum, double fallback) {
    return isfinite(value) ? fmax(minimum, fmin(value, maximum)) : fallback;
}

static inline Theft4HUDProfile theft4_hud_default_profile(void) {
    Theft4HUDProfile profile = {0};
    profile.camera = profile.movement = profile.opacity = 1;
    for (int i = 0; i < Theft4TouchControlCount; ++i) profile.controls[i].scale = 1;
    return profile;
}

static inline Theft4TouchRect theft4_touch_centered_box(double x, double y, double width, double height) {
    Theft4TouchRect rect = {x - width * .5, y - height * .5, width, height};
    return rect;
}

static inline Theft4TouchLayout theft4_touch_layout(double width, double height) {
    const double unit = fmin(58.0, fmax(0.0, fmin(width / 16.0, height / 8.0)));
    const double edge = .24 * unit;
    const double stickDiameter = 2.22 * unit;
    const double stickRadius = stickDiameter * .5;
    const double stickX = edge + 1.62 * unit;
    const double stickY = height * .61;
    const double actionX = width - edge - 1.58 * unit;
    const double actionY = height - edge - 1.63 * unit;
    const double dpadX = width * .325;
    const double dpadY = height - edge - 1.34 * unit;
    const double navY = edge + .48 * unit;
    const double shoulderY = height * .33;

    Theft4TouchLayout layout;
    layout.controls[Theft4TouchMove] = theft4_touch_centered_box(stickX, stickY, stickDiameter, stickDiameter);
    layout.controls[Theft4TouchBack] = theft4_touch_centered_box(width * .5 - .83 * unit, navY, 1.42 * unit, .94 * unit);
    layout.controls[Theft4TouchStart] = theft4_touch_centered_box(width * .5 + .83 * unit, navY, 1.42 * unit, .94 * unit);
    layout.controls[Theft4TouchLB] = theft4_touch_centered_box(edge + 2.25 * unit, shoulderY, unit, unit);
    layout.controls[Theft4TouchRB] = theft4_touch_centered_box(width - edge - 2.28 * unit, shoulderY, unit, unit);
    layout.controls[Theft4TouchLT] = theft4_touch_centered_box(edge + .67 * unit, shoulderY, 1.28 * unit, unit);
    layout.controls[Theft4TouchRT] = theft4_touch_centered_box(width - edge - .67 * unit, shoulderY, 1.28 * unit, unit);

    layout.controls[Theft4TouchY] = theft4_touch_centered_box(actionX, actionY - 1.08 * unit, unit, unit);
    layout.controls[Theft4TouchX] = theft4_touch_centered_box(actionX - 1.08 * unit, actionY, unit, unit);
    layout.controls[Theft4TouchB] = theft4_touch_centered_box(actionX + 1.08 * unit, actionY, unit, unit);
    layout.controls[Theft4TouchA] = theft4_touch_centered_box(actionX, actionY + 1.08 * unit, unit, unit);

    const double cross = .77 * unit;
    layout.controls[Theft4TouchUp] = theft4_touch_centered_box(dpadX, dpadY - .85 * unit, cross, cross);
    layout.controls[Theft4TouchDown] = theft4_touch_centered_box(dpadX, dpadY + .85 * unit, cross, cross);
    layout.controls[Theft4TouchLeft] = theft4_touch_centered_box(dpadX - .85 * unit, dpadY, cross, cross);
    layout.controls[Theft4TouchRight] = theft4_touch_centered_box(dpadX + .85 * unit, dpadY, cross, cross);
    layout.controls[Theft4TouchL3] = theft4_touch_centered_box(width * .5 - .58 * unit, dpadY + .42 * unit, .86 * unit, .86 * unit);
    layout.controls[Theft4TouchR3] = theft4_touch_centered_box(width * .5 + .58 * unit, dpadY + .42 * unit, .86 * unit, .86 * unit);

    const double left = edge + stickRadius;
    const double top = fmax(height * .45, shoulderY + .55 * unit + stickRadius);
    const double right = fmin(dpadX - 1.38 * unit - stickRadius, stickX + .92 * unit);
    const double bottom = fmin(height * .72, height - edge - stickRadius);
    const Theft4TouchRect origins = {left, top, right - left, bottom - top};
    layout.stickOrigins = origins;
    layout.touchMargin = .13 * unit;
    return layout;
}

static inline Theft4TouchLayout theft4_hud_layout(double width, double height, Theft4HUDContext context,
                                                  const Theft4HUDProfile* profile) {
    Theft4TouchLayout result = theft4_touch_layout(width, height);
    if (width <= 0 || height <= 0) return result;
    if (context == Theft4HUDVehicle) {
        // Pedals reach the right thumb while steering stays on the left.
        const Theft4TouchRect accelerate = result.controls[Theft4TouchRT];
        const Theft4TouchRect brake = result.controls[Theft4TouchLT];
        result.controls[Theft4TouchRT] = result.controls[Theft4TouchA];
        result.controls[Theft4TouchLT] = result.controls[Theft4TouchX];
        result.controls[Theft4TouchA] = accelerate;
        result.controls[Theft4TouchX] = brake;
    }
    if (context == Theft4HUDPhone || context == Theft4HUDMenu) {
        const double shift = .48 * result.controls[Theft4TouchUp].height;
        for (int i = Theft4TouchUp; i <= Theft4TouchRight; ++i) result.controls[i].y -= shift;
    }
    for (int i = 0; i < Theft4TouchControlCount; ++i) {
        const Theft4HUDPlacement placement = profile->controls[i];
        const double scale = theft4_hud_limit(placement.scale, .65, 1.6, 1);
        if (!placement.positioned && scale == 1) continue;
        Theft4TouchRect rect = result.controls[i];
        const double w = fmin(width, rect.width * scale), h = fmin(height, rect.height * scale);
        const double fallback_x = rect.x + rect.width * .5, fallback_y = rect.y + rect.height * .5;
        const double x = placement.positioned ? theft4_hud_limit(placement.x, 0, 1, fallback_x / width) * width : fallback_x;
        const double y = placement.positioned ? theft4_hud_limit(placement.y, 0, 1, fallback_y / height) * height : fallback_y;
        result.controls[i] = theft4_touch_centered_box(
            theft4_hud_limit(x, w * .5, width - w * .5, w * .5),
            theft4_hud_limit(y, h * .5, height - h * .5, h * .5), w, h);
        if (i == Theft4TouchMove) {
            // A customized stick starts where the player placed it, with a
            // compact floating range around that position.
            rect = result.controls[i];
            const double r = rect.width * .5, travel = r * .25;
            const double left = fmax(r, rect.x + r - travel), top = fmax(r, rect.y + r - travel);
            const double right = fmin(width - r, rect.x + r + travel);
            const double bottom = fmin(height - r, rect.y + r + travel);
            const Theft4TouchRect origins = {left, top, right - left, bottom - top};
            result.stickOrigins = origins;
        }
    }
    return result;
}
