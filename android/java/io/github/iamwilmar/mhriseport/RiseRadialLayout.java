package io.github.iamwilmar.mhriseport;

final class RiseRadialLayout {
    static final float HOME_X = 0.50f, HOME_Y = 0.50f, WIDTH = 0.36f, HEIGHT = 0.36f;

    static float x(float value) {
        return Float.isFinite(value) ? Math.max(WIDTH / 2, Math.min(1 - WIDTH / 2, value)) : HOME_X;
    }

    static float y(float value) {
        return Float.isFinite(value) ? Math.max(HEIGHT / 2, Math.min(1 - HEIGHT / 2, value)) : HOME_Y;
    }
}
