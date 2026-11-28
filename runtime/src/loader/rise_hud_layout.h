#pragma once
#include <cstdint>
struct Module;
namespace rise { struct Tdb; }
namespace rise_hud_layout {
// Screen-normalized translation: 0 map, 1 item slider, 2 wirebug, 3 weapon technique scroll.
void position(int part, float x, float y);
void update(const Module &, rise::Tdb &, uintptr_t context, uintptr_t manager, uintptr_t encoded_base);
}
