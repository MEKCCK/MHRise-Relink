package io.github.iamwilmar.mhriseport;

final class RiseDpadToggle {
    static void set(Controls controls, boolean shown) {
        controls.shown[Controls.Ctl.DPAD.ordinal()] = shown;
        controls.save();
    }

    static void toggle(Controls controls) {
        set(controls, !controls.shown[Controls.Ctl.DPAD.ordinal()]);
    }
}
