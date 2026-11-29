#pragma once
#include <cstdint>
struct Module;
namespace rise { struct Tdb; }
namespace rise_hud_layout {
// Screen-normalized translation: map, item slider, wirebug, weapon technique scroll, radial and shortcut palette.
void position(int part, float x, float y);
void update(const Module &, rise::Tdb &, uintptr_t context, uintptr_t manager, uintptr_t encoded_base);
}
