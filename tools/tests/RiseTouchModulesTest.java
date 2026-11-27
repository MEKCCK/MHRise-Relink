package io.github.iamwilmar.mhriseport;

public final class RiseTouchModulesTest {
    private static void equal(long expected, long actual, String message) {
        if (expected != actual) throw new AssertionError(message + ": " + actual);
    }

    public static void main(String[] args) {
        RiseAutoZr run = new RiseAutoZr();
        equal(0, run.buttons(false, true, true, 1, 0, 0), "disabled");
        equal(0, run.buttons(true, false, true, 1, 0, 0), "weapon/menu gate");
        equal(0, run.buttons(true, true, false, 1, 0, 0), "no touch stick");
        equal(0, run.buttons(true, true, true, .9f, 0, 0), "below engage threshold");
        equal(Controls.ZR, run.buttons(true, true, true, 1, 0, 0), "ZR, not R");
        equal(Controls.ZR, run.buttons(true, true, true, .85f, 0, 0), "hysteresis");
        equal(0, run.buttons(true, true, true, .7f, 0, 0), "stop moving");
        equal(0, run.buttons(true, true, true, 1, 0, Controls.Y), "item/sheathing interrupts");
        equal(Controls.ZR, run.buttons(true, true, true, 1, 0, 0), "resume");
        run.reset();
        equal(0, run.buttons(true, true, true, .85f, 0, 0), "release resets hysteresis");

        RiseMenuTouch menu = new RiseMenuTouch();
        if (!menu.down(1, 200, 200, 1000)) throw new AssertionError("capture menu");
        equal(0, menu.move(1, 200, 230), "small moves accumulate");
        equal(Controls.DOWN, menu.move(1, 200, 260), "down row");
        equal(0, menu.move(2, 200, 400), "wrong pointer");
        equal(Controls.RIGHT, menu.move(1, 270, 260), "right column");
        menu.up(2);
        equal(Controls.UP, menu.move(1, 270, 190), "other pointer up keeps owner");
        menu.cancel();
        equal(0, menu.move(1, 270, 100), "cancel menu");

        RiseButtonPulse item = new RiseButtonPulse(), arrows = new RiseButtonPulse();
        item.add(Controls.L | Controls.A, 100);
        arrows.add(Controls.DOWN, 100);
        equal(Controls.L, item.buttons(100), "L precedes item edge");
        equal(Controls.DOWN, arrows.buttons(100), "menu independent of item sequence");
        equal(Controls.L, item.buttons(164), "hold L lead");
        equal(Controls.L | Controls.A, item.buttons(165), "item button edge");
        equal(0, item.buttons(265), "release both");
        item.add(Controls.L | Controls.Y, 280);
        equal(0, item.buttons(300), "gap between requests");
        equal(Controls.L, item.buttons(330), "next request begins with L");
        item.cancel();
        equal(0, item.buttons(400), "pause clears item queue");
        equal(0, arrows.buttons(400), "menu pulses end");

        RiseTargetLock lock = new RiseTargetLock();
        equal(RiseTargetLock.NEXT, lock.release(true, false, 90), "tap cycles");
        equal(RiseTargetLock.UNLOCK, lock.release(true, false, 500), "hold unlocks");
        equal(0, lock.release(false, false, 90), "cancel cannot lock");
        equal(0, lock.release(true, true, 90), "drag cannot lock");
        equal(Controls.Ctl.values().length, Controls.HOME.length, "layout covers every control");
        if (Controls.Ctl.AUTO_ZR.combo() || Controls.Ctl.TARGET_LOCK.combo()) throw new AssertionError("dedicated controls are not combos");
        System.out.println("RiseTouchModulesTest OK");
    }
}
