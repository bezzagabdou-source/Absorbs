package com.homti.foot;

import android.view.KeyEvent;

/**
 * Maps Android key codes onto the engine's key codes.
 *
 * <p>The engine indexes its key table by a small integer (ASCII letters and a
 * few control codes, everything below 512 — see {@code actionForKey()} in
 * {@code src/input/input.cpp}). Android's {@link KeyEvent} constants are a
 * completely different numbering, so every controller/D-pad press crosses this
 * table exactly once.
 */
public final class KeyMap {
    public static final int UNMAPPED = -1;

    private KeyMap() {
    }

    public static int toEngineKey(int androidKeyCode) {
        switch (androidKeyCode) {
            // --- movement (WASD) ---
            case KeyEvent.KEYCODE_DPAD_UP:
            case KeyEvent.KEYCODE_W:
                return 'w';
            case KeyEvent.KEYCODE_DPAD_DOWN:
            case KeyEvent.KEYCODE_S:
                return 's';
            case KeyEvent.KEYCODE_DPAD_LEFT:
            case KeyEvent.KEYCODE_A:
                return 'a';
            case KeyEvent.KEYCODE_DPAD_RIGHT:
            case KeyEvent.KEYCODE_D:
                return 'd';

            // --- actions ---
            case KeyEvent.KEYCODE_DPAD_CENTER:
            case KeyEvent.KEYCODE_BUTTON_A:
            case KeyEvent.KEYCODE_J:
                return 'j';   // pass
            case KeyEvent.KEYCODE_BUTTON_B:
            case KeyEvent.KEYCODE_K:
                return 'k';   // shoot
            case KeyEvent.KEYCODE_BUTTON_X:
            case KeyEvent.KEYCODE_L:
                return 'l';   // skill feint
            case KeyEvent.KEYCODE_BUTTON_Y:
            case KeyEvent.KEYCODE_E:
                return 'e';   // sprint
            case KeyEvent.KEYCODE_BUTTON_L1:
            case KeyEvent.KEYCODE_C:
                return 'c';   // tackle
            case KeyEvent.KEYCODE_BUTTON_R1:
            case KeyEvent.KEYCODE_Q:
                return 'q';   // switch player
            case KeyEvent.KEYCODE_BUTTON_START:
            case KeyEvent.KEYCODE_ESCAPE:
                return 27;    // pause

            default:
                return UNMAPPED;
        }
    }
}
