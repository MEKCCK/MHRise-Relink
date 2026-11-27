package io.github.iamwilmar.mhriseport;

// A captured menu drag never becomes a camera swipe or a hunt HUD tap.
final class RiseMenuTouch {
    private int pointer = -1;
    private float lastX, lastY, step;

    boolean down(int id, float x, float y, int height) {
        if (pointer >= 0 || height <= 0) return false;
        pointer = id;
        lastX = x; lastY = y;
        step = Math.max(32, height * 0.055f);
        return true;
    }

    long move(int id, float x, float y) {
        if (id != pointer) return 0;
        float dx = x - lastX, dy = y - lastY;
        float ax = Math.abs(dx), ay = Math.abs(dy);
        if (Math.max(ax, ay) < step || Math.max(ax, ay) < Math.min(ax, ay) * 1.25f) return 0;
        lastX = x; lastY = y;
        return ay > ax ? (dy > 0 ? Controls.DOWN : Controls.UP)
                : (dx > 0 ? Controls.RIGHT : Controls.LEFT);
    }

    void up(int id) { if (id == pointer) cancel(); }
    void cancel() { pointer = -1; }
}
