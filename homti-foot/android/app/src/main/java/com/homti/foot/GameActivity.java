package com.homti.foot;

import android.app.Activity;
import android.os.Bundle;
import android.view.KeyEvent;
import android.view.View;
import android.view.WindowManager;

/**
 * Single full-screen activity: keeps the screen on, hides the system bars and
 * hosts {@link GameView}. All game state lives in the native engine, so this
 * class is only responsible for lifecycle and system UI.
 */
public final class GameActivity extends Activity {

    private GameView gameView;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        hideSystemUi();

        gameView = new GameView(this);
        setContentView(gameView);
    }

    @Override
    protected void onResume() {
        super.onResume();
        hideSystemUi();
        if (gameView != null) {
            gameView.setOverlay(true);
        }
    }

    @Override
    protected void onPause() {
        // The engine keeps running only while its surface exists; surfaceDestroyed
        // stops the loop, so nothing else needs doing here.
        super.onPause();
    }

    @Override
    protected void onDestroy() {
        if (gameView != null) {
            gameView.setOverlay(false);
        }
        super.onDestroy();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            hideSystemUi();
        }
    }

    private void hideSystemUi() {
        final View decor = getWindow().getDecorView();
        decor.setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                        | View.SYSTEM_UI_FLAG_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                        | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                        | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
    }

    @Override
    public boolean onKeyUp(int keyCode, KeyEvent event) {
        if (gameView != null && gameView.handleKey(keyCode, false)) {
            return true;
        }
        return super.onKeyUp(keyCode, event);
    }

    /**
     * Back pauses into an explicit exit instead of killing the match: the
     * brief's pause menu lands with the UI phase, for now a second back
     * press within two seconds leaves.
     */
    private long lastBackPress;

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (keyCode == KeyEvent.KEYCODE_BACK) {
            final long now = System.currentTimeMillis();
            if (now - lastBackPress < 2000L) {
                finish();
                return true;
            }
            lastBackPress = now;
            if (gameView != null) {
                gameView.setOverlay(true);
            }
            return true;
        }
        // D-pad / gamepad keys are forwarded to the engine as key codes so a
        // controller can drive the same action set as the desktop shell.
        if (gameView != null && gameView.handleKey(keyCode, true)) {
            return true;
        }
        return super.onKeyDown(keyCode, event);
    }
}
