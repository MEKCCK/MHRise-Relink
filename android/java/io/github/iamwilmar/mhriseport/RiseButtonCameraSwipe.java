package io.github.iamwilmar.mhriseport;

import java.util.Arrays;

final class RiseButtonCameraSwipe {
    private static final int MAX_POINTERS = 10;
    private final int[] pointers = new int[MAX_POINTERS];
    private final float[] startX = new float[MAX_POINTERS], startY = new float[MAX_POINTERS], height = new float[MAX_POINTERS];
    private int owner = -1;

    RiseButtonCameraSwipe() { Arrays.fill(pointers, -1); }

    boolean down(int id, boolean buttonHeld, float x, float y, float screenHeight) {
        if (id < 0 || !buttonHeld || index(id) >= 0 || !Float.isFinite(x) || !Float.isFinite(y)
                || !Float.isFinite(screenHeight) || screenHeight <= 0) return false;
        for (int i = 0; i < pointers.length; i++) if (pointers[i] < 0) {
            pointers[i] = id;
            startX[i] = x;
            startY[i] = y;
            height[i] = screenHeight;
            return true;
        }
        return false;
    }

    boolean move(int id, float x, float y) {
        int i = index(id);
        if (i < 0 || !Float.isFinite(x) || !Float.isFinite(y)) return false;
        if (owner >= 0) return owner == id;
        if (Math.hypot(x - startX[i], y - startY[i]) <= Math.max(18, height[i] * .025f)) return false;
        owner = id;
        return true;
    }

    boolean owns(int id) { return index(id) >= 0; }

    void up(int id) {
        int i = index(id);
        if (i >= 0) pointers[i] = -1;
        if (owner == id) owner = -1;
    }

    void cancel() {
        Arrays.fill(pointers, -1);
        owner = -1;
    }

    private int index(int id) {
        for (int i = 0; i < pointers.length; i++) if (pointers[i] == id) return i;
        return -1;
    }
}
