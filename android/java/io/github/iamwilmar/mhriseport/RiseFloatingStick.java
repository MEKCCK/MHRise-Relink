package io.github.iamwilmar.mhriseport;

// One finger owns the floating origin; the saved fixed-stick position never changes.
final class RiseFloatingStick {
    private int pointer = -1;
    private float x, y;

    static void setEnabled(Controls controls, boolean enabled) {
        controls.floatingLeftStick = enabled;
        controls.shown[Controls.Ctl.LSTICK.ordinal()] = true;
        controls.save();
    }

    boolean down(int id, float px, float py, int width, int height, float radius) {
        if (pointer >= 0 || id < 0 || width <= 0 || height <= 0 || !Float.isFinite(px)
                || !Float.isFinite(py) || !Float.isFinite(radius) || radius <= 0
                || px < 0 || px > width * 0.46f || py < height * 0.25f || py > height) return false;
        pointer = id;
        x = px;
        y = py;
        return true;
    }

    boolean active() { return pointer >= 0; }
    boolean owns(int id) { return pointer >= 0 && pointer == id; }
    float x() { return x; }
    float y() { return y; }
    void up(int id) { if (owns(id)) cancel(); }
    void cancel() { pointer = -1; }
}
