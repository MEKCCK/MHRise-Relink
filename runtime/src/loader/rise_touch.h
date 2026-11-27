#pragma once
#include <cstdint>
struct Module;
namespace rise { struct Tdb; }
namespace rise_touch {
enum State : unsigned { Menu = 1, HuntHud = 2, CanRun = 4, TargetLocked = 8 };
void update(const Module &, rise::Tdb &, uintptr_t context, uintptr_t manager, uintptr_t encoded_base);
unsigned state();
void target(int action); // 1: next large monster (then off), 2: unlock
}
