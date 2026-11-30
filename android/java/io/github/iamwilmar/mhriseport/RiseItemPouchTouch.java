package io.github.iamwilmar.mhriseport;

// Quest item-pouch input is independent of menu swipes and the hunt HUD/camera gesture.
final class RiseItemPouchTouch {
    private int pointer = -1;
    private float x, y, startX, startY, height;
    private long downAt;
    private boolean moved;

    boolean down(int id, float x, float y, int screenHeight, long time) {
        if (pointer >= 0 || id < 0 || screenHeight <= 0 || !Float.isFinite(x) || !Float.isFinite(y)) return false;
        pointer = id;
        this.x = startX = x;
        this.y = startY = y;
        height = screenHeight;
        downAt = time;
        moved = false;
        return true;
    }

    boolean move(int id, float x, float y) {
        if (id != pointer || !Float.isFinite(x) || !Float.isFinite(y)) return false;
        moved |= Math.hypot(x - startX, y - startY) > slop();
        if (!moved) return false;
        if (Math.hypot(x - this.x, y - this.y) < Math.max(8, height * .007f)) return false;
        this.x = x;
        this.y = y;
        return true;
    }

    boolean tap(int id, float x, float y, long time) {
        if (id != pointer) return false;
        boolean tap = !moved && Float.isFinite(x) && Float.isFinite(y) && time >= downAt && time - downAt <= 400
                && Math.hypot(x - startX, y - startY) <= slop();
        cancel();
        return tap;
    }

    void cancel() { pointer = -1; }

    private float slop() { return Math.max(18, height * .025f); }
}
