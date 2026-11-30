package io.github.iamwilmar.mhriseport;

final class RiseAutoZr {
    private boolean running;

    long buttons(boolean enabled, boolean canRun, boolean stick, float x, float y, long manual) {
        long interrupts = Controls.A | Controls.B | Controls.X | Controls.Y | Controls.L | Controls.R
                | Controls.ZL | Controls.ZR | Controls.PLUS | Controls.MINUS;
        running = enabled && canRun && stick && (manual & interrupts) == 0
                && Math.hypot(x, y) >= (running ? 0.20f : 0.30f);
        return running ? Controls.ZR : 0;
    }

    void reset() { running = false; }
}
