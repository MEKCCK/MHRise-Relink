#include "nnsdk/nvn/mhgu_display.h"
#include <cassert>
#include <limits>

int main() {
    using namespace nvn::mhgu_display;
    auto vp = viewport({10, 20, 1280, 720, -1, 2});
    assert(vp.x == 10 && vp.y == 740 && vp.width == 1280 && vp.height == -720);
    assert(vp.minDepth == 0 && vp.maxDepth == 1);
    vp = viewport({0, 100, 50, -100, .8f, .2f});
    assert(vp.y == 0 && vp.height == 100 && vp.minDepth == .8f && vp.maxDepth == .2f);
    vp = viewport({0, 0, 0, 0, std::numeric_limits<float>::quiet_NaN(), 1});
    assert(vp.width == 1 && vp.height == -1 && vp.minDepth == 0);
    constexpr VkExtent2D fb{1280, 720};
    constexpr VkRect2D full{{0, 0}, fb};
    auto sc = scissor({{-10, -20}, {2000, 2000}}, fb, full);
    assert(sc.offset.x == 0 && sc.offset.y == 0 && sc.extent.width == 1280 && sc.extent.height == 720);
    sc = scissor({{100, 100}, {400, 400}}, fb, {{200, 200}, {200, 100}});
    assert(sc.offset.x == 200 && sc.offset.y == 200 && sc.extent.width == 200 && sc.extent.height == 100);
    sc = scissor({{2000, 0}, {100, 100}}, fb, full);
    assert(sc.extent.width == 0 && sc.extent.height == 0);
    sc = scissor({{1, 1}, {UINT32_MAX, UINT32_MAX}}, fb, full);
    assert(sc.extent.width == 1279 && sc.extent.height == 719);
}
