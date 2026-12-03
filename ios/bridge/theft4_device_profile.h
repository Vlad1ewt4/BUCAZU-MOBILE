#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

// M-series iPads start at 8 GiB. Earlier iPads top out at 6 GiB, so the
// memory tier is a more durable compatibility signal than maintaining a list
// of every iPad hardware identifier.
static inline bool theft4_is_legacy_ipad(bool is_ipad,
                                         uint64_t physical_memory_bytes) {
    return is_ipad && physical_memory_bytes > 0 &&
           physical_memory_bytes < (UINT64_C(8) << 30);
}

// iOS reports slightly less than the marketed RAM capacity. Treat the
// 5-7 GiB physical-memory band as the 6 GiB iPhone tier without maintaining a
// fragile hardware-model allowlist.
static inline bool theft4_is_6gb_iphone(bool is_ipad,
                                        uint64_t physical_memory_bytes) {
    return !is_ipad && physical_memory_bytes >= (UINT64_C(5) << 30) &&
           physical_memory_bytes < (UINT64_C(7) << 30);
}

// Include the 4 GiB tier (iPhone 12/12 mini), allowing for memory reserved by
// iOS. Unknown memory stays generic; the 6 GiB and iPad policies are unchanged.
static inline bool theft4_is_4gb_iphone(bool is_ipad,
                                        uint64_t physical_memory_bytes) {
    return !is_ipad && physical_memory_bytes >= (UINT64_C(3) << 30) &&
           physical_memory_bytes < (UINT64_C(5) << 30);
}

// Share this predicate between the launcher summary and the launch policy so
// the displayed output budget cannot drift from the renderer's selected one.
static inline bool theft4_is_limited_memory_profile(const char *profile) {
    return profile && (strcmp(profile, "iphone-4gb") == 0 ||
                       strcmp(profile, "iphone-6gb") == 0 ||
                       strcmp(profile, "legacy-ipad") == 0);
}

// Existing 6 GiB/iPad/A19 output policy is retained. The new 4 GiB profile
// must not turn an FSR-off Frame Speed choice into an extra upscale pass.
static inline bool theft4_profile_uses_fixed_1080_output(const char *profile,
                                                       bool fsr_enabled) {
    if (!profile) return false;
    if (strcmp(profile, "iphone-4gb") == 0) return fsr_enabled;
    return strcmp(profile, "a19") == 0 ||
           theft4_is_limited_memory_profile(profile);
}

static inline const char *theft4_device_profile_name(
    bool is_ipad, uint64_t physical_memory_bytes, bool is_a19_iphone) {
    if (theft4_is_4gb_iphone(is_ipad, physical_memory_bytes))
        return "iphone-4gb";
    if (theft4_is_6gb_iphone(is_ipad, physical_memory_bytes))
        return "iphone-6gb";
    if (is_a19_iphone) return "a19";
    if (theft4_is_legacy_ipad(is_ipad, physical_memory_bytes))
        return "legacy-ipad";
    return is_ipad ? "ipad" : "generic";
}
