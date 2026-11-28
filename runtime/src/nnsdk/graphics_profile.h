#pragma once
#include "nnsdk/game_profile.h"
#include <cstddef>
#include <iterator>
#include <span>

namespace graphics_profile {
struct Check { uint32_t at, code; };
struct Addresses {
    uint32_t renderer, shadows, lod, occlusion_got;
    uint32_t shadow_setter, dynamic_shadow_setter, shadow_invalidator;
    uint32_t quality_setter, quality_load;
    const Check *checks;
    size_t check_count;
};
inline constexpr Check us_checks[] = {
    {0x7564f1c, 0xf81e0ff3}, {0x7564f28, 0xb9415c08}, {0x7564f40, 0xb9015c01},
    {0x78a0c68, 0xf942c113}, {0x7467ac8, 0xbd003c00}, {0x7467ad0, 0xbd004000},
    {0x78a0d90, 0xf942b508}, {0x78a10dc, 0xf9429d08}, {0x78a10ec, 0xb91a4909},
    {0x5a750, 0x52834b2a}, {0x5a778, 0x52834aca}, {0x7930a18, 0x52834aa8},
    {0x5a5d0, 0xb91a6928}, {0x5a2b8, 0xb91a8d28}, {0x5a6e8, 0xbd1a3100},
    {0x59f90, 0xbd1a4500}, {0x72878, 0xf9468508}, {0x72880, 0x39407508},
    {0x755f374, 0x9134d008}, {0x755f378, 0x885ffd09}, {0x755f37c, 0x11000529}, {0x755f380, 0x880afd09},
    {0x755f384, 0x35ffffaa}, {0x755f388, 0xd65f03c0},
    {0x78a0ea0, 0x90058588}, {0x78a0ea4, 0xf9429d08}, {0x78a0ea8, 0xbd1a7900},
    {0x7936e20, 0xbd5a7901},
};
inline constexpr Check jp_checks[] = {
    {0x75de36c, 0xf81e0ff3}, {0x75de378, 0xb9415c08}, {0x75de390, 0xb9015c01},
    {0x7928c48, 0xf9431513}, {0x74cc118, 0xbd003c00}, {0x74cc120, 0xbd004000},
    {0x7928d70, 0xf9430908}, {0x79290bc, 0xf942f108}, {0x79290cc, 0xb91a4909},
    {0x5a750, 0x52834b2a}, {0x5a778, 0x52834aca}, {0x79b8e88, 0x52834aa8},
    {0x5a5d0, 0xb91a6928}, {0x5a2b8, 0xb91a8d28}, {0x5a6e8, 0xbd1a3100},
    {0x59f90, 0xbd1a4500}, {0x72878, 0xf9463508}, {0x72880, 0x39407508},
    {0x75d87c8, 0x9134d008}, {0x75d87cc, 0x885ffd09}, {0x75d87d0, 0x11000529}, {0x75d87d4, 0x880afd09},
    {0x75d87d8, 0x35ffffaa}, {0x75d87dc, 0xd65f03c0},
    {0x7928e80, 0xf00586c8}, {0x7928e84, 0xf942f108}, {0x7928e88, 0xbd1a7900},
    {0x79bf060, 0xbd5a7901},
};
inline constexpr Addresses us{
    0x12950538, 0x12950580, 0x12950568, 0x12674d08,
    0x7564f1c, 0x7930a18, 0x755f374, 0x78a0ea0, 0x7936e20, us_checks, std::size(us_checks)};
inline constexpr Addresses jp{
    0x12a035e0, 0x12a03628, 0x12a03610, 0x12727c68,
    0x75de36c, 0x79b8e88, 0x75d87c8, 0x7928e80, 0x79bf060, jp_checks, std::size(jp_checks)};
inline const Addresses *for_build_id(const uint8_t *id) {
    const auto *p = game_profile::for_build_id(id);
    return p == &game_profile::kUs1601 ? &us : p == &game_profile::kJp1602 ? &jp : nullptr;
}
inline bool matches(const Addresses &a, const uint8_t *base, size_t size, std::span<const Check> checks) {
    if (!base) return false;
    for (auto at : {a.renderer, a.shadows, a.lod, a.occlusion_got})
        if (!at || uint64_t(at) + 8 > size) return false;
    for (const auto &check : checks) {
        uint32_t code;
        if (uint64_t(check.at) + 4 > size) return false;
        std::memcpy(&code, base + check.at, 4);
        if (code != check.code) return false;
    }
    return true;
}
inline bool matches(const Addresses &a, const uint8_t *base, size_t size) {
    return matches(a, base, size, {a.checks, a.check_count});
}
inline bool matches_settings(const Addresses &a, const uint8_t *base, size_t size) {
    return matches(a, base, size, std::span(a.checks, a.check_count).first(a.check_count - 4));
}
inline bool matches_quality(const Addresses &a, const uint8_t *base, size_t size) {
    return matches(a, base, size, std::span(a.checks, a.check_count).last(4));
}
}
