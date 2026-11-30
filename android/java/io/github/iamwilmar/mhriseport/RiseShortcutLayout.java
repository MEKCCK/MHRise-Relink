package io.github.iamwilmar.mhriseport;

final class RiseShortcutLayout {
    static final float HOME_X = 0.50f, HOME_Y = 0.63f, WIDTH = 0.34f, HEIGHT = 0.26f;

    static float x(float value) {
        return Float.isFinite(value) ? Math.max(WIDTH / 2, Math.min(1 - WIDTH / 2, value)) : HOME_X;
    }

    static float y(float value) {
        return Float.isFinite(value) ? Math.max(HEIGHT / 2, Math.min(1 - HEIGHT / 2, value)) : HOME_Y;
    }
}
