package io.github.iamwilmar.mhriseport;

final class RiseShortcutLayout {
    private static final float PREVIOUS_HOME_X = 0.42f, PREVIOUS_HOME_Y = 0.52f;
    static final float HOME_X = 0.55f, HOME_Y = 0.66f, WIDTH = 0.16f, HEIGHT = 0.14f;

    static float migrateX(float value) { return x(value + HOME_X - PREVIOUS_HOME_X); }
    static float migrateY(float value) { return y(value + HOME_Y - PREVIOUS_HOME_Y); }

    static float x(float value) {
        return Float.isFinite(value) ? Math.max(WIDTH / 2, Math.min(1 - WIDTH / 2, value)) : HOME_X;
    }

    static float y(float value) {
        return Float.isFinite(value) ? Math.max(HEIGHT / 2, Math.min(1 - HEIGHT / 2, value)) : HOME_Y;
    }
}
