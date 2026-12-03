#include "theft4_touch_layout.h"

#include <cassert>
#include <cstdio>

namespace {
bool Overlaps(const Theft4TouchRect& a, const Theft4TouchRect& b) {
    return a.x < b.x + b.width && b.x < a.x + a.width &&
        a.y < b.y + b.height && b.y < a.y + a.height;
}

void CheckInside(const Theft4TouchRect& rect, double width, double height) {
    constexpr double tolerance = 1e-6;
    assert(rect.width > 0 && rect.height > 0);
    assert(rect.x >= -tolerance && rect.y >= -tolerance);
    assert(rect.x + rect.width <= width + tolerance);
    assert(rect.y + rect.height <= height + tolerance);
}
}

int main() {
    // Safe rectangles after insets for compact, landscape phone and tablet
    // layouts, plus a narrow layout during an orientation transition.
    const double sizes[][2] = {{568, 300}, {750, 369}, {838, 402}, {1180, 799}, {320, 568}};
    for (const auto& size : sizes) {
        const auto layout = theft4_touch_layout(size[0], size[1]);
        const auto& stick = layout.controls[Theft4TouchMove];
        const auto& origins = layout.stickOrigins;
        const auto travel = Theft4TouchRect{origins.x - stick.width * .5, origins.y - stick.height * .5,
                                            origins.width + stick.width, origins.height + stick.height};
        CheckInside(origins, size[0], size[1]);
        CheckInside(travel, size[0], size[1]);
        for (int i = 0; i < Theft4TouchControlCount; ++i) {
            CheckInside(layout.controls[i], size[0], size[1]);
            if (i != Theft4TouchMove) assert(!Overlaps(travel, layout.controls[i]));
            for (int j = 0; j < i; ++j) assert(!Overlaps(layout.controls[i], layout.controls[j]));
        }
    }
    const auto phone = theft4_touch_layout(750, 369);
    assert(phone.controls[Theft4TouchA].width >= 44.0);
    assert(phone.controls[Theft4TouchUp].width + 2 * phone.touchMargin >= 44.0);
    std::puts("Touch layout fits safe areas, keeps the floating stick clear, and provides phone-size hit targets");
}
