#include "nnsdk/game_profile.h"

#include <cassert>
#include <cstdint>
#include <cstring>
#include <vector>

static void check_clock(const game_profile::Profile& profile) {
    const uint32_t code[] = {0xbd443661, 0x1e2119cb, 0x1e202160, 0xbd041e60};
    std::vector<uint8_t> text(size_t(profile.fps_limiter_instruction) + sizeof code);
    std::memcpy(text.data() + profile.fps_limiter_instruction, code, sizeof code);
    const size_t main_size = size_t(profile.fps_app_pointer) + sizeof(uint64_t);
    assert(game_profile::matches_game_clock(profile, text.data(), text.size(), main_size));
    assert(!game_profile::matches_game_clock(profile, nullptr, text.size(), main_size));
    assert(!game_profile::matches_game_clock(profile, text.data(), text.size() - 1, main_size));
    assert(!game_profile::matches_game_clock(profile, text.data(), text.size(), main_size - 1));
    auto invalid = profile;
    invalid.fps_limiter_instruction = UINT32_MAX;
    assert(!game_profile::matches_game_clock(invalid, text.data(), text.size(), main_size));
    invalid = profile;
    invalid.fps_app_pointer = UINT32_MAX;
    assert(!game_profile::matches_game_clock(invalid, text.data(), text.size(), main_size));
    const auto& other = profile.app_id == game_profile::kUs1601.app_id
        ? game_profile::kJp1602 : game_profile::kUs1601;
    assert(!game_profile::matches_game_clock(other, text.data(), text.size(), main_size));
    for (size_t i = 0; i < sizeof code; i += sizeof(uint32_t)) {
        text[profile.fps_limiter_instruction + i] ^= 1;
        assert(!game_profile::matches_game_clock(profile, text.data(), text.size(), main_size));
        text[profile.fps_limiter_instruction + i] ^= 1;
    }
}

int main() {
    uint8_t us[32]{};
    uint8_t jp[32]{};
    std::memcpy(us, game_profile::kUs1601BuildId, sizeof us);
    std::memcpy(jp, game_profile::kJp1602BuildId, sizeof jp);
    assert(game_profile::for_build_id(us) == &game_profile::kUs1601);
    assert(game_profile::for_build_id(jp) == &game_profile::kJp1602);
    assert(game_profile::kUs1601.app_id == 0x0100B04011742000ULL);
    assert(game_profile::kJp1602.app_id == 0x0100559011740000ULL);
    assert(game_profile::kUs1601.player_probe.update.rva == 0x5b79bbc);
    assert(game_profile::kUs1601.player_probe.get_instance.rva == 0x2629f0);
    assert(game_profile::kUs1601.player_probe.find_master_player.rva == 0x2b9b9c);
    assert(game_profile::kJp1602.player_probe.update.rva == 0x69e2358);
    assert(game_profile::kJp1602.player_probe.get_instance.rva == 0x262c9c);
    assert(game_profile::kJp1602.player_probe.find_master_player.rva == 0x2b9ef8);
    assert(game_profile::kJp1602.player_probe.update.first_instruction == 0xd10103ff);
    assert(game_profile::kJp1602.player_probe.get_instance.first_instruction == 0xd0092648);
    assert(game_profile::kJp1602.player_probe.find_master_player.first_instruction == 0xf9405428);
    assert(game_profile::kUs1601.managed_runtime.invoke.rva == 0x6b61f2c);
    assert(game_profile::kUs1601.managed_runtime.signature_table_pointer == 0x12a7a798);
    assert(game_profile::kUs1601.managed_runtime.vm_context_pointer == 0x12950358);
    assert(game_profile::kJp1602.managed_runtime.invoke.rva == 0x6b6d74c);
    assert(game_profile::kJp1602.managed_runtime.signature_lookup.rva == 0x6b6d9ec);
    assert(game_profile::kJp1602.managed_runtime.retain.rva == 0x6b4f6a0);
    assert(game_profile::kJp1602.managed_runtime.release.rva == 0x6b4fc28);
    assert(game_profile::kJp1602.managed_runtime.new_string.rva == 0x6b6f0d8);
    assert(game_profile::kJp1602.managed_runtime.allocate_object.rva == 0x6b6f888);
    assert(game_profile::kJp1602.managed_runtime.signature_table_pointer == 0x12b2d7b0);
    assert(game_profile::kJp1602.managed_runtime.vm_context_pointer == 0x12a03400);
    assert(game_profile::kJp1602.managed_runtime.invoke.first_instruction == 0xa9ba6ffc);
    assert(game_profile::kJp1602.managed_runtime.signature_lookup.first_instruction == 0xf8687928);
    assert(game_profile::kJp1602.managed_runtime.retain.first_instruction == 0xa9be4ff4);
    assert(game_profile::kJp1602.managed_runtime.release.first_instruction == 0xa9bd57f6);
    assert(game_profile::kJp1602.managed_runtime.new_string.first_instruction == 0xa9bb67fa);
    assert(game_profile::kJp1602.managed_runtime.allocate_object.first_instruction == 0xf81c0ff7);
    assert(game_profile::kUs1601.fps_app_pointer == 0x12950348);
    assert(game_profile::kUs1601.fps_limiter_instruction == 0x6b04828);
    assert(game_profile::kJp1602.fps_app_pointer == 0x12a033f0);
    assert(game_profile::kJp1602.fps_limiter_instruction == 0x6b106d8);
    assert(game_profile::kUs1601.application_entries.app_pointer == 0x12674850);
    assert(game_profile::kUs1601.application_entries.pointer_dereferences == 2);
    assert(game_profile::kJp1602.application_entries.app_pointer == 0x12a033f0);
    assert(game_profile::kJp1602.application_entries.pointer_dereferences == 1);
    assert(game_profile::kJp1602.application_entries.begin_rendering == 0x7bd1804);
    assert(game_profile::kJp1602.application_entries.end_rendering == 0x7bd1884);
    assert(game_profile::has_verified_address_features(us));
    assert(!game_profile::has_verified_address_features(jp));
    assert(game_profile::has_managed_mod_features(us));
    assert(game_profile::has_managed_mod_features(jp));
    assert(game_profile::kJp1602.live.scene_manager_pointer == 0x127277f8);
    assert(game_profile::kJp1602.live.runtime_type_pointer == 0x12727790);
    assert(game_profile::kJp1602.live.native_type_registry == 0x12b3f048);
    assert(game_profile::kJp1602.live.motion_node_lookup.rva == 0x7ddf52c);
    assert(game_profile::kJp1602.live.motion_node_lookup.first_instruction == 0xd100c3ff);
    assert(game_profile::kUs1601.live.scene_manager_pointer == 0x12674898);
    assert(game_profile::kUs1601.live.runtime_type_pointer == 0x12674830);
    assert(game_profile::kUs1601.live.native_type_registry == 0x12a8c030);
    assert(game_profile::kUs1601.live.motion_node_lookup.rva == 0x7d2513c);
    assert(!game_profile::kUs1601.mod_ui_present_fallback);
    assert(game_profile::kJp1602.mod_ui_present_fallback);
    uint8_t unknown[32]{};
    assert(game_profile::for_build_id(unknown) == nullptr);
    assert(!game_profile::has_managed_mod_features(unknown));
    check_clock(game_profile::kUs1601);
    check_clock(game_profile::kJp1602);
    return 0;
}
