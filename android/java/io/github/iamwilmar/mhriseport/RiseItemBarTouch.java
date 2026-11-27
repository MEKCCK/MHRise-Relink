package io.github.iamwilmar.mhriseport;

// The Rise hunt HUD item bar: tap uses the selected item; one horizontal swipe changes one item.
final class RiseItemBarTouch {
    static final long PASS_THROUGH = -1;
    static final long USE_ITEM = Controls.Y;
    static final long NEXT_ITEM = Controls.L | Controls.A;
    static final long PREVIOUS_ITEM = Controls.L | Controls.Y;

    private static final float ZONE_LEFT = 0.66f;
    private static final float ZONE_TOP = 0.82f;
    private static final long TAP_LIMIT_MS = 400;

    private int pointerId = -1;
    private float startX, startY, width, height;
    private long downAt;
    private boolean moved, swiped;

    boolean down(int id, float x, float y, int width, int height, long timeMs) {
        if (pointerId >= 0 || width <= 0 || height <= 0 || x < width * ZONE_LEFT || y < height * ZONE_TOP)
            return false;
        pointerId = id;
        startX = x;
        startY = y;
        this.width = width;
        this.height = height;
        downAt = timeMs;
        moved = swiped = false;
        return true;
    }

    long move(int id, float x, float y) {
        if (id != pointerId || swiped) return 0;
        float dx = x - startX, dy = y - startY;
        long command = swipe(dx, dy);
        if (command != 0) swiped = true;
        if (Math.hypot(dx, dy) > Math.max(height * 0.025f, 24f)) {
            moved = true;
            // Keep a gradual horizontal drag until the wider item-switch threshold.
            if (command == 0 && Math.abs(dy) > Math.abs(dx) * 1.5f) {
                reset();
                return PASS_THROUGH;
            }
        }
        return command;
    }

    long up(int id, float x, float y, long timeMs) {
        if (id != pointerId) return 0;
        float dx = x - startX, dy = y - startY;
        long command = swiped ? 0 : swipe(dx, dy);
        if (command == 0 && !swiped) {
            if (!moved && Math.hypot(dx, dy) <= Math.max(height * 0.025f, 24f)
                    && timeMs >= downAt && timeMs - downAt <= TAP_LIMIT_MS)
                command = USE_ITEM;
            else
                command = PASS_THROUGH;
        }
        reset();
        return command;
    }

    void cancel(int id) {
        if (id == pointerId) reset();
    }

    void cancel() {
        reset();
    }

    private long swipe(float dx, float dy) {
        float distance = Math.abs(dx);
        if (distance < Math.max(width * 0.04f, 32f) || distance < Math.abs(dy) * 1.5f) return 0;
        return dx < 0 ? NEXT_ITEM : PREVIOUS_ITEM;
    }

    private void reset() {
        pointerId = -1;
        moved = swiped = false;
    }
}
