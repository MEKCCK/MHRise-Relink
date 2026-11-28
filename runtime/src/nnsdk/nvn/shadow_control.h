#pragma once
namespace nvn::shadow_control {
inline bool bindless_arrays(bool shadows_disabled) { return !shadows_disabled; }

class Visibility {
    bool suppressed_ = false;
public:
    bool update(bool disabled) {
        const bool rebuild = suppressed_ && !disabled;
        suppressed_ = disabled;
        return rebuild;
    }
};
}
