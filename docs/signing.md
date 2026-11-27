# Local APK signing

Use `tools/build_signed_apk.ps1` for release APKs in this workspace. It reuses the private keystore and properties stored outside Git at `D:\Tools\MHRiseSigning`, enables the Lua MOD runtime, builds the native runtime, and signs `build\mhriseport-jp-mod-adapt-signed.apk`. The regular `tools/build_apk.sh` intentionally keeps its existing debug-signing default; use the PowerShell wrapper whenever this signing identity must be preserved.

Do not copy the keystore or its properties into the repository or share the password. The key must be backed up privately; losing it means Android will reject updates signed with a replacement key.
