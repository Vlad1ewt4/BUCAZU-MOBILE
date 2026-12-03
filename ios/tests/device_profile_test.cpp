#include "theft4_device_profile.h"
#include "theft4_output_policy.h"

#include <cassert>
#include <cstring>

int main() {
    constexpr uint64_t GiB = UINT64_C(1) << 30;
    constexpr uint64_t MiB = UINT64_C(1) << 20;
    assert(theft4_is_legacy_ipad(true, 4 * GiB));
    assert(theft4_is_legacy_ipad(true, 6 * GiB));
    assert(!theft4_is_legacy_ipad(true, 8 * GiB));
    assert(!theft4_is_legacy_ipad(false, 4 * GiB));
    assert(!theft4_is_legacy_ipad(true, 0));
    assert(theft4_is_6gb_iphone(false, 6 * GiB));
    assert(theft4_is_6gb_iphone(false, 5662 * MiB));
    assert(!theft4_is_6gb_iphone(false, 4 * GiB));
    assert(!theft4_is_6gb_iphone(false, 8 * GiB));
    assert(!theft4_is_6gb_iphone(true, 6 * GiB));
    assert(theft4_is_4gb_iphone(false, 4 * GiB));
    assert(theft4_is_4gb_iphone(false, 3660 * MiB));
    assert(theft4_is_4gb_iphone(false, 3 * GiB));
    assert(!theft4_is_4gb_iphone(false, 3 * GiB - 1));
    assert(!theft4_is_4gb_iphone(false, 5 * GiB));
    assert(!theft4_is_4gb_iphone(false, 0));
    assert(!theft4_is_4gb_iphone(true, 4 * GiB));
    assert(std::strcmp(theft4_device_profile_name(false, 4 * GiB, false),
                       "iphone-4gb") == 0);
    assert(std::strcmp(theft4_device_profile_name(false, 0, false),
                       "generic") == 0);
    assert(std::strcmp(theft4_device_profile_name(false, 8 * GiB, false),
                       "generic") == 0);
    assert(theft4_is_limited_memory_profile("iphone-4gb"));
    assert(theft4_is_limited_memory_profile("iphone-6gb"));
    assert(theft4_is_limited_memory_profile("legacy-ipad"));
    assert(!theft4_is_limited_memory_profile("generic"));
    assert(!theft4_is_limited_memory_profile("a19"));
    assert(!theft4_is_limited_memory_profile(nullptr));
    assert(theft4_profile_uses_fixed_1080_output("iphone-4gb", true));
    assert(!theft4_profile_uses_fixed_1080_output("iphone-4gb", false));
    assert(theft4_profile_uses_fixed_1080_output("iphone-6gb", false));
    assert(theft4_profile_uses_fixed_1080_output("legacy-ipad", false));
    assert(theft4_profile_uses_fixed_1080_output("a19", false));
    assert(!theft4_profile_uses_fixed_1080_output("generic", true));
    assert(!theft4_profile_uses_fixed_1080_output(nullptr, true));
    for (uint32_t height = 540; height <= 900; height += 180) {
        const bool capped = theft4_profile_uses_fixed_1080_output("iphone-4gb", false);
        const auto output = capped
            ? theft4_output_policy_for_fixed_1080_lab_selected_aspect(height, false, 2080, 1170)
            : theft4_output_policy_for_lab(height, false, 2080, 1170);
        assert(!output.fsr1 && output.render_height == height);
        assert(output.output_height == height && output.output_width == height * 16 / 9);
    }
    // iPhone 12's 16:9 fit is 2080x1170. At the same 540p scene setting,
    // selecting the limited-memory policy must bound output at 1920x1080.
    const auto original = theft4_output_policy_for_lab(540, true, 2080, 1170);
    const auto limited = theft4_output_policy_for_fixed_1080_lab_selected_aspect(
        540, true, 2080, 1170);
    assert(original.output_width == 2080 && original.output_height == 1170);
    assert(limited.render_width == original.render_width);
    assert(limited.render_height == original.render_height);
    assert(limited.output_width == 1920 && limited.output_height == 1080);
    assert(limited.fsr1 && limited.video_width == original.video_width &&
           limited.video_height == original.video_height);
    assert(std::strcmp(theft4_device_profile_name(true, 4 * GiB, false),
                       "legacy-ipad") == 0);
    assert(std::strcmp(theft4_device_profile_name(true, 8 * GiB, false),
                       "ipad") == 0);
    assert(std::strcmp(theft4_device_profile_name(false, 6 * GiB, false),
                       "iphone-6gb") == 0);
    assert(std::strcmp(theft4_device_profile_name(false, 6 * GiB, true),
                       "iphone-6gb") == 0);
    assert(std::strcmp(theft4_device_profile_name(false, 8 * GiB, true),
                       "a19") == 0);
}
