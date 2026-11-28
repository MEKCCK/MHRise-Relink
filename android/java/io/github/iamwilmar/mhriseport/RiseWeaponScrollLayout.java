package io.github.iamwilmar.mhriseport;

final class RiseWeaponScrollLayout {
    static final float HOME_X = 0.54f, HOME_Y = 0.89f, WIDTH = 0.14f, HEIGHT = 0.14f;
    static float x(float value) {
        return Float.isFinite(value) ? Math.max(WIDTH / 2, Math.min(1 - WIDTH / 2, value)) : HOME_X;
    }
    static float y(float value) {
        return Float.isFinite(value) ? Math.max(HEIGHT / 2, Math.min(1 - HEIGHT / 2, value)) : HOME_Y;
    }
}
