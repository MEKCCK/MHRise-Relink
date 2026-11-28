package io.github.iamwilmar.mhriseport;

// Keep stick ownership changes, including neutral/release, while suppressing identical JNI packets.
final class RiseTouchOutput {
    private long buttons = -1;
    private int sticks = -1;
    private float lx, ly, rx, ry;

    boolean changed(long next, int on, float x, float y, float u, float v) {
        boolean changed = buttons != next || sticks != on
                || ((on & 1) != 0 && (lx != x || ly != y))
                || ((on & 2) != 0 && (rx != u || ry != v));
        buttons = next; sticks = on;
        lx = x; ly = y; rx = u; ry = v;
        return changed;
    }

    static int pollDelay(boolean pulse, boolean touching) {
        return pulse ? 16 : touching ? 50 : 120;
    }
}
