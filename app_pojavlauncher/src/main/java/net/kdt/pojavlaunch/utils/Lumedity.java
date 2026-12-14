package net.kdt.pojavlaunch.utils;

public final class Lumedity {
    private static boolean loaded = false;

    private Lumedity() {
    }

    public static synchronized boolean load() {
        if (loaded) return true;

        try {
            System.loadLibrary("lumedity");
            loaded = true;
            return true;
        } catch (UnsatisfiedLinkError | SecurityException e) {
            loaded = false;
            return false;
        }
    }

    public static String getVersion() {
        if (!load()) return "Unavailable";
        return nativeGetVersion();
    }

    public static String getAbi() {
        if (!load()) return "Unavailable";
        return nativeGetAbi();
    }

    private static native String nativeGetVersion();
    private static native String nativeGetAbi();
}
