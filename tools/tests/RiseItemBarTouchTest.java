package io.github.iamwilmar.mhriseport;

public final class RiseItemBarTouchTest {
    private static void check(boolean ok, String name) {
        if (!ok) throw new AssertionError(name);
    }

    private static void equal(long expected, long actual, String name) {
        if (expected != actual) throw new AssertionError(name + ": expected " + expected + ", got " + actual);
    }

    public static void main(String[] args) {
        RiseItemBarTouch touch = new RiseItemBarTouch();
        check(!touch.down(1, 500, 900, 1000, 1000, 0), "outside lower-right zone");

        check(touch.down(1, 700, 900, 1000, 1000, 10), "tap starts");
        equal(Controls.Y, touch.up(1, 704, 902, 100), "tap uses selected item");

        check(touch.down(2, 800, 900, 1000, 1000, 200), "left swipe starts");
        equal(Controls.L | Controls.A, touch.move(2, 730, 900), "left swipe selects next");
        equal(0, touch.up(2, 700, 900, 240), "swipe does not also use item");

        check(touch.down(3, 700, 900, 1000, 1000, 300), "right swipe starts");
        equal(Controls.L | Controls.Y, touch.move(3, 770, 900), "right swipe selects previous");
        equal(0, touch.up(3, 770, 900, 330), "right swipe does not also use item");

        check(touch.down(4, 700, 900, 1000, 1000, 400), "vertical drag starts");
        equal(RiseItemBarTouch.PASS_THROUGH, touch.move(4, 702, 850), "vertical drag is passed to game");
        equal(0, touch.up(4, 702, 850, 450), "passed touch is no longer captured");

        check(touch.down(5, 700, 900, 1000, 1000, 500), "long tap starts");
        equal(RiseItemBarTouch.PASS_THROUGH, touch.up(5, 700, 900, 1000), "long tap is passed to game");

        check(touch.down(6, 700, 900, 1000, 1000, 1100), "cancelled touch starts");
        touch.cancel(6);
        equal(0, touch.up(6, 700, 900, 1120), "cancel does not use item");
        check(touch.down(7, 2800, 1320, 3168, 1440, 1200), "high-resolution gradual swipe");
        for (int dx = 8; dx < 127; dx += 8)
            equal(0, touch.move(7, 2800 - dx, 1320), "horizontal drag retains pointer below switch threshold");
        equal(0, touch.move(99, 2500, 1320), "unrelated pointer cannot trigger swipe");
        check(!touch.down(8, 2900, 1320, 3168, 1440, 1220), "second pointer cannot take item bar");
        equal(Controls.L | Controls.A, touch.move(7, 2660, 1320), "gradual swipe finally selects next");
        equal(0, touch.up(7, 2660, 1320, 1400), "no item use after gradual swipe");
        check(touch.down(9, 2800, 1320, 3168, 1440, 1500), "cancel during partial drag");
        equal(0, touch.move(9, 2760, 1320), "partial drag retained");
        touch.cancel();
        equal(0, touch.up(9, 2600, 1320, 1600), "cancelled drag never selects or uses");
        float ox = RiseItemBarLayout.offsetX(.43f, 1000), oy = RiseItemBarLayout.offsetY(.41f, 1000);
        check(!touch.down(10, 800, 900, 1000, 1000, 1700, ox, oy), "old item position no longer captures");
        check(touch.down(10, 400, 400, 1000, 1000, 1700, ox, oy), "moved item position captures");
        equal(0, touch.move(11, 300, 400), "other pointer cannot swipe moved bar");
        equal(Controls.L | Controls.A, touch.move(10, 330, 400), "moved item swipe uses screen delta");
        equal(0, touch.up(10, 330, 400, 1750), "moved swipe never uses item");
        check(touch.down(12, 400, 400, 1000, 1000, 1800, ox, oy), "moved item tap");
        equal(Controls.Y, touch.up(12, 400, 400, 1850), "moved item tap uses selected item");
        check(!touch.down(13, 400, 400, 1000, 1000, 1900, Float.NaN, oy), "invalid offset rejected");
        System.out.println("RiseItemBarTouchTest OK");
    }
}
