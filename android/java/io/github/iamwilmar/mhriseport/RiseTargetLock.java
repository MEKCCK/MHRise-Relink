package io.github.iamwilmar.mhriseport;

final class RiseTargetLock {
    static final int NEXT = 1, UNLOCK = 2;

    int release(boolean lifted, boolean moved, long heldMs) {
        if (!lifted || moved || heldMs < 0) return 0;
        return heldMs >= 500 ? UNLOCK : NEXT;
    }
}
