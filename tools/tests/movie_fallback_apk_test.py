#!/usr/bin/env python3
"""Guard against shipping an APK with the MP4 fallback compiled out."""
import sys
from zipfile import BadZipFile, ZipFile

APK_LIBRARY = "lib/arm64-v8a/libnnsdk.so"
REQUIRED = (
    b"[movie] ffmpeg: stream ",
    b"[movie] ffmpeg: %d pistas utilizables",
)


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: movie_fallback_apk_test.py APK")
    try:
        with ZipFile(sys.argv[1]) as apk:
            library = apk.read(APK_LIBRARY)
    except (BadZipFile, KeyError, OSError) as error:
        raise SystemExit(f"movie fallback APK test failed: {error}") from error
    missing = [text.decode() for text in REQUIRED if text not in library]
    if missing:
        raise SystemExit("movie fallback APK test failed: native fallback is missing " + ", ".join(missing))
    print("movie fallback APK test: PASS (FFmpeg demuxer is in libnnsdk.so)")


if __name__ == "__main__":
    main()
