package io.github.iamwilmar.mhriseport;

// A captured menu drag never becomes a camera swipe or a hunt HUD tap.
final class RiseMenuTouch {
    private int pointer = -1;
    private float lastX, lastY, step;
    private float startX, startY;
    private long downAt;
    private boolean moved;

    boolean down(int id, float x, float y, int height) {
        return down(id, x, y, height, 0);
    }

    boolean down(int id, float x, float y, int height, long time) {
        if (pointer >= 0 || id < 0 || height <= 0 || !Float.isFinite(x) || !Float.isFinite(y)) return false;
        pointer = id;
        startX = lastX = x; startY = lastY = y;
        downAt = time;
        moved = false;
        step = Math.max(32, height * 0.055f);
        return true;
    }

    long move(int id, float x, float y) {
        if (pointer < 0 || id != pointer || !Float.isFinite(x) || !Float.isFinite(y)) return 0;
        if (Math.hypot(x - startX, y - startY) > step * .45f) moved = true;
        float dx = x - lastX, dy = y - lastY;
        float ax = Math.abs(dx), ay = Math.abs(dy);
        if (Math.max(ax, ay) < step || Math.max(ax, ay) < Math.min(ax, ay) * 1.25f) return 0;
        lastX = x; lastY = y;
        return ay > ax ? (dy > 0 ? Controls.DOWN : Controls.UP)
                : (dx > 0 ? Controls.RIGHT : Controls.LEFT);
    }

    void up(int id) { if (id == pointer) cancel(); }
    boolean tap(int id, float x, float y, long time) {
        if (pointer < 0 || id != pointer) return false;
        boolean tap = !moved && Float.isFinite(x) && Float.isFinite(y) && time >= downAt && time - downAt <= 400
                && Math.hypot(x - startX, y - startY) <= step * .45f;
        cancel();
        return tap;
    }
    void cancel() { pointer = -1; }
}
