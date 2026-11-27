package io.github.iamwilmar.mhriseport;

final class RiseAutoZrSwitch {
    static void set(Controls controls, boolean enabled) {
        controls.autoZr = enabled;
        controls.save();
    }

    static void toggle(Controls controls) { set(controls, !controls.autoZr); }
}
