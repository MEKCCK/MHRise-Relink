#include "loader/tdb71.h"
#include "nnsdk/graphics_profile.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

static uint32_t word(const std::vector<uint8_t> &v, size_t at) {
    assert(at + 4 <= v.size());
    uint32_t x; std::memcpy(&x, v.data() + at, 4); return x;
}
static uint32_t pair_address(const std::vector<uint8_t> &v, uint32_t at, uint32_t load = 4) {
    auto a = word(v, at), b = word(v, at + load);
    assert((a & 0x9f000000) == 0x90000000 && (a & 31) == ((b >> 5) & 31));
    int64_t imm = ((a >> 5) & 0x7ffff) * 4 + ((a >> 29) & 3);
    if (imm & (1 << 20)) imm -= 1 << 21;
    uint32_t scale;
    if ((b & 0xffc00000) == 0xf9400000) scale = 8;
    else { assert((b & 0xffc00000) == 0x91000000); scale = 1; }
    return uint32_t((at & ~4095) + imm * 4096 + ((b >> 10) & 4095) * scale);
}
static void check(const char *path, const game_profile::Profile &p) {
    std::ifstream file(path, std::ios::binary);
    assert(file);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), {});
    const auto original_size = bytes.size();
    bytes.resize(std::max(bytes.size(), size_t(p.live.native_type_registry) + 16));
    const bool jp = &p == &game_profile::kJp1602;
    const auto *gfx = graphics_profile::for_build_id(p.build_id);
    assert(gfx && graphics_profile::matches(*gfx, bytes.data(), bytes.size()));
    assert(!graphics_profile::matches(*gfx, nullptr, bytes.size()));
    assert(!graphics_profile::matches(*gfx, bytes.data(), 4));
    const auto at = gfx->checks[0].at;
    bytes[at] ^= 1;
    assert(!graphics_profile::matches(*gfx, bytes.data(), bytes.size()));
    bytes[at] ^= 1;
    assert(pair_address(bytes, 0x3c464) == p.live.scene_manager_pointer);
    assert(pair_address(bytes, 0x364c0, 8) == p.live.runtime_type_pointer);
    assert(pair_address(bytes, jp ? 0x6b69a3c : 0x6b5e21c) == p.live.native_type_registry);
    assert(pair_address(bytes, gfx->quality_setter) == gfx->renderer);
    assert(pair_address(bytes, jp ? 0x7928c44 : 0x78a0c64) == gfx->shadows);
    assert(pair_address(bytes, jp ? 0x7928d6c : 0x78a0d8c) == gfx->lod);
    assert(pair_address(bytes, 0x72874) == gfx->occlusion_got);
    assert(word(bytes, p.live.motion_node_lookup.rva) == p.live.motion_node_lookup.first_instruction);
    for (auto entry : {p.player_probe.update, p.player_probe.get_instance, p.player_probe.find_master_player,
                       p.managed_runtime.invoke, p.managed_runtime.signature_lookup})
        assert(word(bytes, entry.rva) == entry.first_instruction);
    Module main;
    main.base = bytes.data(); main.size = bytes.size(); main.seg_size[2] = uint32_t(original_size);
    rise::Tdb db(main);
    for (auto [type, method, argc] : {
            std::tuple{"snow.player.PlayerManager", "findMasterPlayer", 0},
            {"snow.player.PlayerManager", "update", 0},
            {"snow.player.PlayerBase", "isWeaponOn", 0}, {"snow.player.PlayerBase", "isInput", 0},
            {"snow.gui.GuiManager", "IsPlayerAllInputDisable", 0},
            {"snow.gui.GuiManager", "isMenuFullOpen", 0}, {"snow.gui.GuiManager", "isOpenHud", 0},
            {"snow.CameraManager", "get_RefTargetCameraManager", 0},
            {"snow.camera.TargetCameraManager", "ChangeTargetCamera", 1},
            {"snow.camera.TargetCameraManager", "ChangeTargetEnemy", 1},
            {"snow.camera.TargetCameraManager", "UnlockTargetEnemy", 0},
            {"snow.enemy.EnemyCharacterBase", "get_isBossEnemy", 0},
            {"snow.enemy.EnemyCharacterBase", "isDieBehaviorActive", 0},
            {"via.SceneManager", "get_MainView", 0}, {"via.SceneView", "get_PrimaryCamera", 0},
            {"via.Camera", "get_ViewMatrix", 0}, {"via.Camera", "get_ProjectionMatrix", 0}})
        assert(db.lookup_method(db.find(type), method, argc));
    auto target = db.find("snow.camera.TargetCameraManager");
    auto list = db.lookup_method(target, "GetTargetEnemyList", 0);
    auto result = db.full_name(db.parameter_type(db.signature_offset(list), 0));
    std::cout << p.id << " target list: " << result << std::endl;
    assert(result.find("snow.camera.TargetCameraManager.TargetEnemyList") != std::string::npos);
    auto entry = db.find("snow.camera.TargetCameraManager.TargetEnemyList");
    auto enemy_field = db.lookup_field(entry, "_RefEnemy");
    assert(enemy_field >= 0 && db.field(size_t(enemy_field), entry).type == db.find("snow.enemy.EnemyCharacterBase"));
    assert(db.lookup_field(entry, "_TargetPossibleType") >= 0);
    auto mode = db.find("snow.camera.TargetCameraManager.TargetCameraType");
    auto field = db.lookup_field(mode, "Continue");
    assert(field >= 0 && rise::read<int32_t>(db.byte_pool, db.literal_offset(uint32_t(field))) == 2);
    auto possible = db.find("snow.camera.TargetCameraManager.TargetPossibleType");
    field = db.lookup_field(possible, "Possible");
    assert(field >= 0 && rise::read<int32_t>(db.byte_pool, db.literal_offset(uint32_t(field))) == 2);
    std::cout << p.id << " live/graphics addresses and touch metadata OK\n";
}
int main(int argc, char **argv) {
    assert(argc == 3);
    check(argv[1], game_profile::kUs1601);
    check(argv[2], game_profile::kJp1602);
}
