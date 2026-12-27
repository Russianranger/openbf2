package com.mackillergr.bf2;

/** Named actions reach the normal native BF2 input samples, including stance constraints. */
final class GameplayActions {
    private GameplayActions() {}
    static native void nativeAction(int action, boolean down);
    static native void nativeReset();
    static native int nativeState();
    private static native long nativeAmmo();
    static long ammo() { try { return nativeAmmo(); } catch (UnsatisfiedLinkError loading) { return 0; } }
    static void send(ControllerBindings.Action action, boolean down) {
        try { nativeAction(action.ordinal(), down); } catch (UnsatisfiedLinkError loading) { }
    }
    static boolean matchMenus(int state) { return (state & 64) != 0; }
    static boolean tactical(int state) { return (state & (8 | 64 | 128)) == (8 | 64); }
    // Transient HUD input follows the named actions in AndroidActionState.h.
    static final int ORDERS = ControllerBindings.Action.SPAWN.ordinal() + 1;
    static final int PAN_LEFT = ORDERS + 1, PAN_UP = ORDERS + 2, PAN_RIGHT = ORDERS + 3, PAN_DOWN = ORDERS + 4;
    static void pointer(int action, boolean down) {
        try { nativeAction(action, down); } catch (UnsatisfiedLinkError loading) { }
    }
    static void reset() { try { nativeReset(); } catch (UnsatisfiedLinkError loading) { } }
    static int state() { try { return nativeState(); } catch (UnsatisfiedLinkError loading) { return 0; } }
}
