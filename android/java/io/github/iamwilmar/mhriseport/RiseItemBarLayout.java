package io.github.iamwilmar.mhriseport;

final class RiseItemBarLayout {
    static final float HOME_X = 0.83f, HOME_Y = 0.91f, WIDTH = 0.34f, HEIGHT = 0.18f;
    static float x(float value) {
        return Float.isFinite(value) ? Math.max(WIDTH / 2, Math.min(1 - WIDTH / 2, value)) : HOME_X;
    }
    static float y(float value) {
        return Float.isFinite(value) ? Math.max(HEIGHT / 2, Math.min(1 - HEIGHT / 2, value)) : HOME_Y;
    }
    static float offsetX(float center, int width) { return (x(center) - HOME_X) * width; }
    static float offsetY(float center, int height) { return (y(center) - HOME_Y) * height; }
}
