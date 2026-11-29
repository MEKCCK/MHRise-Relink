package io.github.iamwilmar.mhriseport;

final class RiseMenuPointerTouch {
    private static final long TAP_LIMIT_MS = 400;

    private int pointer = -1;
    private float startX, startY, slop;
    private long downAt;
    private boolean dragging;

    boolean down(int id, float x, float y, int height, long time) {
        if (pointer >= 0 || id < 0 || height <= 0 || !Float.isFinite(x) || !Float.isFinite(y)) return false;
        pointer = id;
        startX = x;
        startY = y;
        slop = Math.max(18, height * 0.025f);
        downAt = time;
        dragging = false;
        return true;
    }

    boolean move(int id, float x, float y) {
        if (pointer < 0 || id != pointer || !Float.isFinite(x) || !Float.isFinite(y)) return false;
        dragging |= Math.hypot(x - startX, y - startY) > slop;
        return dragging;
    }

    boolean tap(int id, float x, float y, long time) {
        if (pointer < 0 || id != pointer) return false;
        boolean tap = !dragging && Float.isFinite(x) && Float.isFinite(y) && time >= downAt
                && time - downAt <= TAP_LIMIT_MS && Math.hypot(x - startX, y - startY) <= slop;
        cancel();
        return tap;
    }

    void cancel() { pointer = -1; }
}
