package io.github.iamwilmar.mhriseport;

final class RiseThermalBoost {
    static boolean allowed(int status, int moderate) {
        return status < moderate;
    }
}
