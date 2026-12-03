#pragma once

#include <math.h>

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
