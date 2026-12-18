package com.camerastrike.game.ui;

import android.content.Context;
import android.graphics.Typeface;
import android.util.AttributeSet;
import android.view.View;
import android.widget.HorizontalScrollView;
import android.widget.LinearLayout;
import android.widget.TextView;

import androidx.core.content.ContextCompat;

import com.camerastrike.game.R;
import com.camerastrike.game.jni.NativeBridge;

import java.util.Locale;

/**
 * Armory strip: one tappable chip per weapon (12 total), scrollable and
 * RTL-aware (HorizontalScrollView flips automatically under RTL layouts).
 *
 * <p>Titles and stats come from string resources keyed by the stable weapon
 * id ({@code weapon_<id>}), so all three locales stay in sync with the C++
 * table. Selection is visual only — the game state lives in the engine.</p>
 */
public final class ArmoryView extends HorizontalScrollView {

    /** UI thread. */
    public interface Listener {
        void onWeaponSelected(int index);
    }

    private final LinearLayout row;
    private TextView[] chips;
    private Listener listener;
    private int selected = 0;

    public ArmoryView(Context context, AttributeSet attrs) {
        super(context, attrs);
        setHorizontalScrollBarEnabled(false);
        setClipToPadding(false);

        row = new LinearLayout(context);
        row.setOrientation(LinearLayout.HORIZONTAL);
        final int pad = dp(8);
        row.setPadding(pad, pad, pad, pad);
        addView(row, new LayoutParams(LayoutParams.WRAP_CONTENT,
                LayoutParams.WRAP_CONTENT));
        buildChips();
    }

    public void setListener(Listener newListener) {
        this.listener = newListener;
    }

    public int getSelected() {
        return selected;
    }

    /** Programmatically highlights a chip (e.g. after restoring state). */
    public void setSelectedWeapon(int index, boolean notify) {
        if (chips == null || index < 0 || index >= chips.length) {
            return;
        }
        selected = index;
        refreshSelection();
        if (notify) {
            Listener l = listener;
            if (l != null) {
                l.onWeaponSelected(index);
            }
        }
    }

    private void buildChips() {
        int count = NativeBridge.nativeWeaponCount();
        chips = new TextView[count];
        final int padH = dp(12);
        final int padV = dp(8);
        final int gap = dp(6);

        for (int i = 0; i < count; i++) {
            final int index = i;
            String id = NativeBridge.nativeWeaponId(i);
            float[] stats = NativeBridge.nativeWeaponStats(i);

            TextView chip = new TextView(getContext());
            chip.setTypeface(Typeface.DEFAULT_BOLD);
            chip.setTextSize(13);
            chip.setTextColor(ContextCompat.getColor(getContext(), R.color.text_primary));
            chip.setGravity(android.view.Gravity.CENTER);
            chip.setPadding(padH, padV, padH, padV);

            String title = resolveString("weapon_" + id, id);
            int mag = Math.round(stats[2]);
            String magStr = mag < 0 ? "—" : String.valueOf(mag);
            String statLine = getString(R.string.armory_stats,
                    Math.round(stats[0]), Math.round(stats[1]), magStr);
            chip.setText(title + "\n" + statLine);

            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.WRAP_CONTENT,
                    LinearLayout.LayoutParams.WRAP_CONTENT);
            lp.setMarginEnd(gap);
            row.addView(chip, lp);
            chips[i] = chip;

            chip.setOnClickListener(v -> setSelectedWeapon(index, true));
        }
        refreshSelection();
    }

    private void refreshSelection() {
        if (chips == null) {
            return;
        }
        for (int i = 0; i < chips.length; i++) {
            TextView chip = chips[i];
            final boolean on = (i == selected);
            chip.setSelected(on);
            chip.setBackgroundResource(on ? R.drawable.chip_bg_selected : R.drawable.chip_bg);
            chip.setTextColor(ContextCompat.getColor(getContext(),
                    on ? R.color.neon_cyan : R.color.text_primary));
            if (on) {
                final int target = Math.max(0,
                        chip.getLeft() + chip.getWidth() / 2 - getWidth() / 2);
                post(() -> smoothScrollTo(target, 0));
            }
        }
    }

    private String resolveString(String name, String fallback) {
        int resId = getResources().getIdentifier(name, "string",
                getContext().getPackageName());
        return resId != 0 ? getString(resId) : fallback;
    }

    private String getString(int resId, Object... args) {
        return getResources().getString(resId, args);
    }

    private int dp(float value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }
}
