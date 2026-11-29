package io.github.iamwilmar.mhriseport;

// Item selection holds L before the A/Y edge; every command has a released interval.
final class RiseButtonPulse {
    private final long[] queue = new long[32];
    private int head, size;
    private long started = -1;

    void add(long buttons, long now) {
        if (buttons == 0 || size == queue.length) return;
        queue[(head + size++) % queue.length] = buttons;
        if (started < 0) started = now;
    }

    long buttons(long now) {
        if (size == 0) return 0;
        long command = queue[head];
        boolean item = (command & Controls.L) != 0 && (command & (Controls.A | Controls.Y)) != 0;
        long elapsed = now - started;
        int lead = item ? 65 : 0, press = 100, gap = 65;
        if (elapsed >= lead + press + gap) {
            head = (head + 1) % queue.length;
            if (--size == 0) { started = -1; return 0; }
            started = now;
            return buttons(now);
        }
        if (elapsed < lead) return Controls.L;
        if (elapsed < lead + press) return command;
        return 0;
    }

    boolean active() { return size != 0; }
    void cancel() { head = size = 0; started = -1; }
}
