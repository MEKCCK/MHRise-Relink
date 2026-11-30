#pragma once

#include <cstdint>
#include <cstring>

namespace game_profile {

struct ApplicationEntries {
    uint32_t app_pointer;
    uint8_t pointer_dereferences;
    uint32_t begin_rendering;
    uint32_t end_rendering;
};

struct CodeAddress {
    uint32_t rva;
    uint32_t first_instruction;
};

struct PlayerProbeAddresses {
    CodeAddress update;
    CodeAddress get_instance;
    CodeAddress find_master_player;
};

struct ManagedRuntimeAddresses {
    CodeAddress invoke;
    CodeAddress signature_lookup;
    CodeAddress retain;
    CodeAddress release;
    CodeAddress new_string;
    CodeAddress allocate_object;
    uint32_t signature_table_pointer;
    uint32_t vm_context_pointer;
    uint32_t vm_context_table_offset;
    uint32_t vm_context_count_offset;
};

struct Profile {
    const char* id;
    const char* version;
    uint64_t app_id;
    const uint8_t* build_id;
    bool address_features_verified;
    bool managed_mod_features_verified;
    bool mod_ui_present_fallback;
    uint32_t fps_app_pointer;
    uint32_t fps_limiter_instruction;
    ApplicationEntries application_entries;
    PlayerProbeAddresses player_probe;
    ManagedRuntimeAddresses managed_runtime;
    struct LiveAddresses {
        uint32_t scene_manager_pointer;
        uint32_t runtime_type_pointer;
        uint32_t native_type_registry;  // NativeTypes vector header (items, size, capacity).
        CodeAddress motion_node_lookup;
    } live;
};

inline constexpr uint8_t kUs1601BuildId[32] = {
    0x55, 0xd5, 0x0c, 0xa1, 0x80, 0x5e, 0x9c, 0x5b, 0xba, 0x50, 0x8d, 0x60, 0x1a, 0xdd, 0x85, 0x2f,
    0x25, 0x5a, 0x32, 0xba};
inline constexpr uint8_t kJp1602BuildId[32] = {
    0xd2, 0xfd, 0x97, 0x77, 0x93, 0x81, 0xfb, 0x9a, 0x83, 0x6c, 0x67, 0x41, 0x92, 0xd0, 0x13, 0x3a,
    0xdb, 0xf4, 0xac, 0xac};

inline constexpr Profile kUs1601{
    "us-16.0.1", "16.0.1", 0x0100B04011742000ULL, kUs1601BuildId, true,
    true, false, 0x12950348, 0x6b04828, {0x12674850, 2, 0, 0},
    {{0x5b79bbc, 0xd10103ff}, {0x2629f0, 0xf00920a8},
     {0x2b9b9c, 0xf9405428}},
    {{0x6b61f2c, 0xa9ba6ffc}, {0x6b621cc, 0xf8687928},
     {0x6b43e80, 0}, {0x6b44408, 0}, {0x6b638b8, 0},
     {0x6b64068, 0}, 0x12a7a798, 0x12950358, 0x408, 0x410},
    {0x12674898, 0x12674830, 0x12a8c030, {0x7d2513c, 0xd100c3ff}}};
inline constexpr Profile kJp1602{
    "jp-16.0.2", "16.0.2", 0x0100559011740000ULL, kJp1602BuildId, true,
    true, true, 0x12a033f0, 0x6b106d8,
    {0x12a033f0, 1, 0x7bd1804, 0x7bd1884},
    {{0x69e2358, 0xd10103ff}, {0x262c9c, 0xd0092648},
     {0x2b9ef8, 0xf9405428}},
    {{0x6b6d74c, 0xa9ba6ffc}, {0x6b6d9ec, 0xf8687928},
     {0x6b4f6a0, 0xa9be4ff4}, {0x6b4fc28, 0xa9bd57f6},
     {0x6b6f0d8, 0xa9bb67fa}, {0x6b6f888, 0xf81c0ff7},
     0x12b2d7b0, 0x12a03400, 0x408, 0x410},
    {0x127277f8, 0x12727790, 0x12b3f048, {0x7ddf52c, 0xd100c3ff}}};

inline const Profile* for_build_id(const uint8_t* build_id) {
    if (!build_id) return nullptr;
    if (std::memcmp(build_id, kUs1601.build_id, sizeof kUs1601BuildId) == 0) return &kUs1601;
    if (std::memcmp(build_id, kJp1602.build_id, sizeof kJp1602BuildId) == 0) return &kJp1602;
    return nullptr;
}

inline bool has_verified_address_features(const uint8_t* build_id) {
    const Profile* profile = for_build_id(build_id);
    return profile && profile->address_features_verified;
}

inline bool has_managed_mod_features(const uint8_t* build_id) {
    const Profile* profile = for_build_id(build_id);
    return profile && profile->managed_mod_features_verified;
}

inline bool matches_game_clock(const Profile& profile, const uint8_t* base, size_t text_size, size_t main_size) {
    // Verify the MaxFps load, division and dt store independently of unrelated address features.
    constexpr uint32_t code[] = {0xbd443661, 0x1e2119cb, 0x1e202160, 0xbd041e60};
    return base && profile.fps_limiter_instruction && profile.fps_app_pointer &&
           uint64_t(profile.fps_limiter_instruction) + sizeof code <= text_size &&
           uint64_t(profile.fps_app_pointer) + sizeof(uint64_t) <= main_size &&
           std::memcmp(base + profile.fps_limiter_instruction, code, sizeof code) == 0;
}

}  // namespace game_profile
