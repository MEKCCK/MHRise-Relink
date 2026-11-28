# Game version profiles

The launcher/runtime recognizes and routes two exact main-module profiles. The touch, camera and graphics additions documented below have not been tested on an Android device:

| Profile | NPDM title ID | `main` build ID (NSO module-ID prefix) | Required RomFS update marker |
|---|---|---|---|
| US 16.0.1 | `0100B04011742000` | `55d50ca1805e9c5bba508d601add852f255a32ba` | `re_chunk_000.pak.patch_015.pak` |
| Japan 16.0.2 | `0100559011740000` | `d2fd97779381fb9a836c674192d0133adbf4acac` | `re_chunk_000.pak.patch_016.pak` |

`android/.../Game.java` is the launcher profile registry. `DumpScanner` validates the NPDM title ID and the NSO build ID as a pair, then requires the matching RomFS update. It derives DLC indices from the selected profile's title ID. Native runtime identity is resolved from the loaded `main` module's build ID in `runtime/src/nnsdk/game_profile.h`, and the loader rejects a non-empty `profile=` route tag that disagrees with it. Old route files without the tag remain accepted and the profile is inferred from `main`; save-title checks and `nn::oe::GetDisplayVersion` use that identity rather than a fixed US constant.

The launcher stores a separate game-folder pointer and data-folder pointer per profile. The selected profile is exported through the legacy `game_folder.txt`, `carpeta.txt`, and `rutas.txt` interfaces while a game runs, so existing native and Java subsystems keep their current path contract. The two versions must use different data folders: saves, mods, cheats, game settings, and shader caches then remain isolated. App-level launcher preferences such as language, touch/control layout, and GPU-driver selection remain shared by the installed app. An older installation's existing profile is migrated in place without moving its files.

## JP safety boundary

The JP 16.0.2 profile is recognized and routed to its own ExeFS, RomFS, DLC, title ID, save identity, and displayed game version. It does **not** reuse the US 16.0.1 address map. The 60 FPS clock has a JP-specific app-pointer and limiter-instruction profile, checked against the exact main build at runtime. Application-entry callbacks use a separate JP map for the `via.Application` pointer and the
`BeginRendering`/`EndRendering` slots. After the first present where the app object is initialized,
the runtime verifies all 269 names against `via.ModuleEntry` and checks those two function targets
before installing wrappers. The present-driven MOD UI remains active while waiting for this check
and stops once the frame hook is installed. The JP 16.0.2 profile now has its own verified `PlayerManager.update`, singleton and
`findMasterPlayer` entries, managed Invoke/signature-table locations, allocation and retain/release
entry points, and VM-context slot. The probe resolves method rows by TDB name/arity rather than
reusing US row indices; runtime instruction guards fail closed if the loaded module differs. This
enables the same managed reflection and Lua hook path for both profiles. Camera projection,
native singleton lookup, runtime type lookup and motion-node lookup now select their own US/JP
addresses. Game-side graphics settings and dynamic resolution use graphics_profile.h, with
separate instruction guards for settings and resolution. No US RVA is used for the JP profile.
The FPS clock and application-entry/UI maps keep their separate profile fields. See
touch-modules.md for the independent input modules, address evidence and verification limits.

Recognition and a successful build do not prove that the Japanese game is playable. The JP profile still needs the same runtime-level validation as any new game build: launch, title/menu, a scene, controls, audio, exit, and save/reload on an Android ARM64 device. Version-specific optional mods are not claimed compatible merely because the base profile is recognized.
