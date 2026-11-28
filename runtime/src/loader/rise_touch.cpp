#include "loader/rise_touch.h"
#include "loader/application_lua.h"
#include "loader/live_read.h"
#include "loader/lua_values.h"
#include <android/log.h>
#include <atomic>
#include <chrono>
#include <lua.hpp>
#include <memory>
#include <mutex>
#include <string>

namespace rise_touch {
namespace {
using Clock = std::chrono::steady_clock;
std::atomic<unsigned> flags{Menu};
std::atomic<int64_t> sampled{0};
std::atomic<int> request{0};
std::atomic<bool> interacting_now{false};
std::atomic<int64_t> last_sample{0}, retry_after{0};
int64_t now_ms() { return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count(); }
constexpr char game_state[] =
#include "rise_game_state.lua.h"
;
constexpr char target_lock[] =
#include "rise_target_lock.lua.h"
;
struct Runtime {
    rise::ReadFrame frame;
    std::unique_ptr<lua_State, decltype(&lua_close)> vm{luaL_newstate(), lua_close};
    int state = LUA_NOREF, lock = LUA_NOREF;
    std::string last_error[2];
    Runtime(const Module &main, rise::Tdb &db, uintptr_t context, uintptr_t manager, uintptr_t base)
        : frame{main, db, context, manager, base} {
        if (!vm) throw std::runtime_error("Touch runtime allocation failed");
        auto *L = vm.get();
        luaL_requiref(L, "_G", luaopen_base, 1);
        lua_pop(L, 1);
        mod_lua::open_values(L);
        rise::open_live_read(L, frame);
        state = load(game_state);
        lock = load(target_lock);
    }
    int load(const char *code) {
        auto *L = vm.get();
        if (luaL_loadstring(L, code) || lua_pcall(L, 0, 1, 0)) { error(); return LUA_NOREF; }
        return luaL_ref(L, LUA_REGISTRYINDEX);
    }
    void error(int module = 0) {
        const char *text = lua_tostring(vm.get(), -1);
        std::string message = text ? text : "Non-string touch module error";
        if (message != last_error[module]) {
            __android_log_print(ANDROID_LOG_ERROR, "RiseTouch", "%s", message.c_str());
            last_error[module] = std::move(message);
        }
        lua_pop(vm.get(), 1);
    }
};
}
unsigned state() {
    return now_ms() - sampled.load(std::memory_order_acquire) < 300 ? flags.load() : Menu;
}
void interacting(bool active) { interacting_now.store(active, std::memory_order_relaxed); }
void target(int action) {
    if (action == 0) request.store(0);
    else if (action == 2) request.store(-1);
    else if (action == 1) {
        int value = request.load();
        while (value >= 0 && value < 8 && !request.compare_exchange_weak(value, value + 1)) {}
    }
}
void update(const Module &main, rise::Tdb &db, uintptr_t context, uintptr_t manager, uintptr_t base) {
    static thread_local bool updating = false;
    if (updating) return;
    static std::unique_ptr<Runtime> runtime;
    const auto now = now_ms();
    const int interval = interacting_now.load(std::memory_order_relaxed) ? 45 : 100;
    if (!context || !manager || now < retry_after.load() || (now - last_sample.load() < interval && !request.load())) return;
    std::unique_lock guard(mod_lua::lua_mutex(), std::try_to_lock);
    if (!guard.owns_lock()) return;
    struct Guard { bool &flag; Guard(bool &v) : flag(v) { flag = true; } ~Guard() { flag = false; } } entered(updating);
    if (now < retry_after.load() || (now - last_sample.load() < interval && !request.load())) return;
    last_sample.store(now);
    try {
        if (!runtime) runtime = std::make_unique<Runtime>(main, db, context, manager, base);
        auto &r = *runtime;
        auto *L = r.vm.get();
        r.frame.context = context; r.frame.manager = manager;
        unsigned result = Menu;
        if (r.state != LUA_NOREF) {
            lua_rawgeti(L, LUA_REGISTRYINDEX, r.state);
            if (lua_pcall(L, 0, 1, 0)) r.error();
            else { result = unsigned(lua_tointeger(L, -1)); lua_pop(L, 1); }
        }
        const bool playing = (result & HuntHud) != 0;
        int action = request.exchange(0);
        if (!playing) action = 0;
        if (r.lock != LUA_NOREF) {
            const int calls = action > 0 ? action : 1;
            for (int i = 0; i < calls; ++i) {
                lua_rawgeti(L, LUA_REGISTRYINDEX, r.lock);
                lua_pushinteger(L, action < 0 ? 2 : action > 0 ? 1 : 0);
                lua_pushboolean(L, playing);
                if (lua_pcall(L, 2, 1, 0)) { r.error(1); break; }
                if (lua_toboolean(L, -1)) result |= TargetLocked; else result &= ~TargetLocked;
                lua_pop(L, 1);
            }
        }
        lua_gc(L, LUA_GCSTEP, 32);
        flags.store(result);
        sampled.store(now, std::memory_order_release);
    } catch (const std::exception &e) {
        __android_log_print(ANDROID_LOG_ERROR, "RiseTouch", "%s", e.what());
        flags.store(Menu); sampled.store(0); runtime.reset(); retry_after.store(now + 1000);
    }
}
}
