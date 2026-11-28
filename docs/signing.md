# Local APK signing

Use tools/build_signed_apk.ps1 for local release APKs. Store the private keystore and properties outside Git in the directory set by RISE_SIGNING_DIR. The script enables the Lua MOD runtime, builds the native runtime, signs build/mhriseport-jp-mod-adapt-signed.apk, and verifies the canonical signing certificate (SHA-256 773546b88c066a7d5cb4c951a3d27b5a6968fbffe2514a0553bfde396e2f57ad).

GitHub releases use the same certificate and alias elite. Set RELEASE_KEYSTORE_B64 and RELEASE_KS_PASS to the keystore and its password; the workflow rejects artifacts signed with another certificate. The regular tools/build_apk.sh retains its debug-signing default, so use the PowerShell wrapper for local APKs that must update an existing installation.

Do not copy the keystore or its properties into the repository or share the password. Back up the key privately; losing it means Android will reject updates signed with a replacement key.
