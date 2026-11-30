# Touch modules and JP address adaptation (2026-11-28)

Source changes belong to this repository. This change does not modify save handling,
replace existing I2F black-line fixes, or attempt the deferred moving-scene flicker fix.

## Independent modules

| Feature | Implementation | Behavior |
| --- | --- | --- |
| Custom touch-button icon | Controls.isCustomIcon, SettingsMenu, TouchPad | Replaces an existing on-screen game button's default drawing with a user image; original proportions and alpha silhouette are kept without clipping to preset shapes. Existing layout image import/export is reused. |
| Auto ZR | android/java/io/github/iamwilmar/mhriseport/RiseAutoZr.java | One-third touch-stick travel, sheathed weapon, gameplay input enabled; native ZR with hysteresis. Action buttons suspend it. |
| Auto ZR switch | RiseAutoZrSwitch.java | Separate on-screen control and settings switch; saved in controls preferences and layout exports. |
| Large-monster lock | RiseTargetLock.java, runtime/src/loader/rise_target_lock.lua.h | Tap Lock to cycle eligible living large monsters, then unlock. Hold at least 500 ms to unlock. Restores the previous camera mode. |
| Menu drag and tap | RiseMenuPointerTouch.java, rise_menu_pointer.cpp, rise_menu_pointer.lua.h | Touch down/move/up are sent to the live GUI hit-test. Menu and item-pouch drags select the item under the finger continuously; a short release confirms it after revalidation. The old D-pad swipe conversion is removed. |
| Hunt item bar | RiseItemBarTouch.java | Tap Y, horizontal swipe L+A/L+Y. Gradual high-resolution drags retain their pointer until the switch threshold. |
| Button sequencing | RiseButtonPulse.java | Item-bar selection holds L 65 ms before A/Y; pulses last 100 ms and have a release interval. Menu taps use the live GUI pointer route. |
| Game-state bridge | runtime/src/loader/rise_game_state.lua.h, rise_touch.cpp | Uses the existing verified PlayerManager update entry; independent built-in Lua state, no user script or MOD UI needed. |
| D-pad visibility | RiseDpadToggle.java | Dedicated shortcut toggles the existing D-pad; hiding it releases its held directions. |
| Floating left stick | RiseFloatingStick.java | A touch in the left movement area creates a temporary stick; releasing hides it. Turning the mode off restores the fixed stick and its saved position. |
| Map layout | RiseMapLayout.java, rise_map_layout.lua.h | The layout editor moves the quest minimap through its own game View transform. |
| Item-bar layout | RiseItemBarLayout.java, rise_item_layout.lua.h | Separate game View transform and matching item-bar touch-region offset. |
| Wirebug and quest-book layout | RiseWirebugLayout.java, rise_quest_layout.lua.h | Independent editor handles and transforms; the JP HUD's `root_HunterWire` and quest target's `_pnl_top` are moved separately. |
| Weapon scroll / 技书 | RiseWeaponScrollLayout.java, rise_weapon_scroll_layout.lua.h | One editor handle moves the dedicated weapon-technique View once; its scroll icon, diamond base and prompts retain their game-defined relative positions. Other HUD Views remain independent. |
| HUD transform scheduling | rise_hud_layout.cpp, rise_hud_transform.lua.h | Each HUD module keeps only numeric transform state. Zero offset restores the game position; stable offsets are rechecked at 250 ms rather than every frame. |
| Touch output | RiseTouchOutput.java | Suppresses identical JNI input packets, preserves stick ownership/release edges, and reduces idle polling without changing the renderer's frame rate. |
| Button-assisted camera swipe | RiseButtonCameraSwipe.java | A second finger can turn the camera after a virtual game button is held; independent of the ordinary camera-swipe setting. |
| Vulkan display adaptation | runtime/src/nnsdk/nvn/mhgu_display.cpp | MHGU viewport/depth/scissor semantics adapted to Rise draw state; also maps direct-menu input into the displayed picture, excluding black bars. Internal renderer path, not shown in Settings. |
| Graphics addresses | runtime/src/nnsdk/graphics_profile.h | Version-specific game graphics settings and dynamic resolution; each has its own code guard. |

The Java controls use existing native input merging, so physical-controller buttons remain independent.
Gesture priority is MOD window / editor / visible virtual controls, then game menu, hunt item bar,
and hunt camera. A captured gesture cannot change owners just because its pointer moved a little.
Pause, cancellation, edit mode and view detachment clear synthetic buttons and gesture queues.
A stale native state sample disables run and hunt item actions; menu navigation remains available.

Direct menu taps use actual GUI hit tests and SelectItem.ListIndex rather than guessed screen rows.
Explicit routes cover title/main menus, facility lists, shop buying and the active item-box grid;
other pages can use their MenuListCtrlBase/ScrollListCtrlBase. Hidden/disabled items, ambiguous
active managers, changed objects/pages, holds, drags and cancellation do not confirm. This is
not a promise that every custom game page exposes a supported list controller. The direct-tap
module has a bounded queue, expires stale events, runs only when needed and uses its own Lua VM.
The loader asks the renderer for picture-coordinate conversion through nnsdk_game_point, without
linking the loader to Vulkan or sharing menu logic with the render backend.

The editor exposes separate MAP and ITEMS handles; they are layout controls, not synthetic
game buttons. Floating-stick, D-pad visibility, map and item positions are saved with the existing
controls preferences and JSON layouts. MAP refers to the quest minimap, not the full-screen map.

The built-in state bridge is compiled with MHRISE_LUA_DEBUG (the signed build script enables it).
It does not install user hooks, modify the user's Lua files, or depend on them being enabled.
State-read and target-lock errors are caught separately. No object pointer is retained between
updates; only the target-manager identity and previous camera mode are remembered.

## MHGU reference boundary

References were read only from a local MHGU reference repository:
runtime/touch.cpp, runtime/hle/mousecam.c, runtime/hle/itembar.h,
runtime/host_input.c and runtime/nvn/vulkan/exec.c.
No MHGU game addresses, 32-bit game-object offsets or APK executable code were copied to Rise.

The backend work is an ongoing **compatibility adaptation to Rise**, with the per-area mapping
and remaining gaps in nvn-vulkan-adaptation.md. Existing equivalent Rise implementations retain
ownership of shaders, render targets, resources, submission and presentation. This round also
adapts depth-format capability checks, sampler LOD rules and optional D24-as-D32 depth-bias units.
It does not replace the backend with MHGU C sources or claim complete MHGU feature parity.
The existing black-line shader fix and save code are preserved.

## JP fixed addresses

RVA values below are specific to NSO build ID d2fd97779381fb9a836c674192d0133adbf4acac.
The runtime checks all 32 module-ID bytes, including the zero suffix.

| Entry / storage | US 16.0.1 | JP 16.0.2 |
| --- | --- | --- |
| SceneManager pointer slot | 0x12674898 | 0x127277f8 |
| Runtime System.Type table slot | 0x12674830 | 0x12727790 |
| Native DTI registry | 0x12a8c030 | 0x12b3f048 |
| Motion-node lookup | 0x7d2513c | 0x7ddf52c |
| Renderer pointer | 0x12950538 | 0x12a035e0 |
| Shadow system pointer | 0x12950580 | 0x12a03628 |
| Mesh LOD pointer | 0x12950568 | 0x12a03610 |
| GPU occlusion GOT slot | 0x12674d08 | 0x12727c68 |
| Shadow-size setter | 0x7564f1c | 0x75de36c |
| Dynamic-shadow setter | 0x7930a18 | 0x79b8e88 |
| Shadow-cache invalidation | 0x755f374 | 0x75d87c8 |
| Image-quality setter | 0x78a0ea0 | 0x7928e80 |
| RenderOutput quality load | 0x7936e20 | 0x79bf060 |

sdk.hook was already enabled for JP through managed_mod_features_verified. It continues to
resolve each method from the initialized TDB and the JP PlayerManager anchor, rather than using
US function RVAs. This patch adds the missing address consumers above. Primary-camera methods
are looked up by via.SceneManager.get_MainView and via.SceneView.get_PrimaryCamera.

Target-camera metadata was checked against both binaries: GetTargetEnemyList returns
List<TargetCameraManager.TargetEnemyList>, not a list of enemies. The module extracts
_RefEnemy, filters _TargetPossibleType == Possible, get_isBossEnemy() and
isDieBehaviorActive(), and passes the resulting enemy to ChangeTargetEnemy.
TargetCameraType.Continue and TargetPossibleType.Possible are both 2 in these two builds.

## Checks and limits

Host checks: tools/tests/run_touch_modules.ps1 runs Java gesture, pulse, auto-ZR and lock-button
tests, C++ display geometry and version-profile tests, and the embedded state/target scripts
against Lua mock objects. profile_image_test.cpp additionally checks the real US/JP expanded
images, pointer-producing instruction pairs, code guards, metadata signatures and enum constants.
These images are analysis inputs, not bundled game files. No device is used by these tests.

Additional host checks cover menu tapping/drag cancellation, actual embedded pointer Lua,
item-box and scroll cursor selection, popup blocking, picture-coordinate mapping, invalid LOD
ranges, depth-format capabilities, optional depth-bias dispatch and one-shot shadow-cache
invalidation when shadows are re-enabled. The real-image test verifies that both regional
dynamic-shadow setters branch to the guarded shadow invalidator.

HEAT work reduces redundant JNI calls and idle state/HUD polling. It does not cap FPS, reduce
resolution/quality, disable GPU features or change frame generation. No temperature or power
measurement has been made, so no numerical HEAT improvement is claimed.

The provided JP main was checked against the expanded image with all three NSO segment SHA-256
hashes. Build success and host mocks do not prove in-game behavior. Menu-state timing, target
camera behavior, HUD hit regions, real FPS and graphics behavior still need device validation.
