package io.github.iamwilmar.mhriseport;

final class RiseMapLayout {
    static final float HOME_X = 0.13f, HOME_Y = 0.78f, WIDTH = 0.18f, HEIGHT = 0.26f;
    static float x(float value) {
        return Float.isFinite(value) ? Math.max(WIDTH / 2, Math.min(1 - WIDTH / 2, value)) : HOME_X;
    }
    static float x(float value, float contentRight) {
        float right = Float.isFinite(contentRight) ? Math.max(WIDTH, Math.min(1, contentRight)) : 1;
        return Float.isFinite(value) ? Math.max(WIDTH / 2, Math.min(right - WIDTH / 2, value)) : HOME_X;
    }
    static float contentRight(int width, int height, float aspect) {
        if (width <= 0 || height <= 0 || !Float.isFinite(aspect) || aspect <= 0) return 1;
        float screenAspect = (float) width / height;
        return screenAspect <= aspect + 0.01f ? 1 : (1 + aspect / screenAspect) / 2;
    }
    static float y(float value) {
        return Float.isFinite(value) ? Math.max(HEIGHT / 2, Math.min(1 - HEIGHT / 2, value)) : HOME_Y;
    }
}
