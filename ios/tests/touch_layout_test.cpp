#include "theft4_touch_layout.h"
#include "theft4_hud_guest_state.h"

#include <cassert>
#include <cstdio>
#include <map>
#include <optional>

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

int changes = 0;
void ContextChanged() { ++changes; }

void CheckGuestContexts() {
    std::map<uint64_t, uint32_t> memory;
    const auto read = [&](uint64_t address) -> std::optional<uint32_t> {
        const auto it = memory.find(address);
        if (it == memory.end()) return std::nullopt;
        return it->second;
    };
    const auto context = [&] { return theft4::hud::ReadContext(read, read); };
    assert(context() == Theft4HUDOnFoot);
    memory[0x82A98778] = 0;
    memory[0x82C01C70] = 0x900000;
    memory[0x900000 + 1400] = 0x910000;
    memory[0x910000 + 572] = 0x20000000;
    assert(context() == Theft4HUDOnFoot);
    memory[0x910000 + 2688] = 0x920000;
    assert(context() == Theft4HUDVehicle);
    memory[0x831D4DD4] = 1;
    memory[0x831D534C] = 0;
    memory[0x82B3A0F0] = 3;
    memory[0x82B39990 + 3 * 4] = 0x930000;
    assert(context() == Theft4HUDVehicle);
    memory[0x930000 + 17] = 0;
    assert(context() == Theft4HUDPhone);
    memory[0x82BFA144] = 1;
    memory[0x82BFA13C] = 1;
    assert(context() == Theft4HUDMenu);
    memory[0x82BFA13C] = 2;
    assert(context() == Theft4HUDPhone);
    memory[0x831D534C] = 1;
    assert(context() == Theft4HUDVehicle);
    memory[0x910000 + 572] = 0;
    assert(context() == Theft4HUDOnFoot);

    theft4_touch_observe_context(ContextChanged);
    theft4_touch_publish_context(Theft4HUDVehicle);
    theft4_touch_publish_context(Theft4HUDVehicle);
    assert(theft4_touch_context() == Theft4HUDVehicle && changes == 1);
    theft4_touch_publish_context(Theft4HUDPhone);
    assert(theft4_touch_context() == Theft4HUDPhone && changes == 2);
    theft4_touch_observe_context(nullptr);
    theft4_touch_publish_context(Theft4HUDMenu);
    assert(!theft4_touch_context_observed() && changes == 2);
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
    Theft4HUDProfile profile{};
    for (auto& placement : profile.controls) placement.scale = 1;
    const auto vehicle = theft4_hud_layout(750, 369, Theft4HUDVehicle, &profile);
    assert(vehicle.controls[Theft4TouchRT].y > phone.controls[Theft4TouchRT].y);
    profile.controls[Theft4TouchA] = {1, 1, 1.6, true};
    profile.controls[Theft4TouchMove] = {0, 0, 1.6, true};
    for (const auto& size : sizes) {
        const auto customized = theft4_hud_layout(size[0], size[1], Theft4HUDOnFoot, &profile);
        const auto& stick = customized.controls[Theft4TouchMove];
        const auto& origins = customized.stickOrigins;
        CheckInside(customized.controls[Theft4TouchA], size[0], size[1]);
        CheckInside(stick, size[0], size[1]);
        CheckInside({origins.x - stick.width * .5, origins.y - stick.height * .5,
                     origins.width + stick.width, origins.height + stick.height}, size[0], size[1]);
    }
    CheckGuestContexts();
    std::puts("HUD profiles, editable safe areas, guest context priority and change notifications passed");
}
